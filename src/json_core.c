#include "json_core.h"
#include "yyjson.h"
#include <float.h>
#include <stdlib.h>
#include <string.h>

#if defined(__MWERKS__) && defined(__POWERPC__)
/* CodeWarrior's DBL_MAX refers to a constant in the vendor library. */
#define RBJSON_DOUBLE_MAX 1.7976931348623157e308
#else
#define RBJSON_DOUBLE_MAX DBL_MAX
#endif

struct rbjson_doc {
    yyjson_mut_doc *tree;
    char *borrowed_input;
    unsigned long references;
    rbjson_view *views;
    size_t storage_used;
    size_t storage_limit;
    unsigned long revision;
    int can_reclaim;
    int has_detached_views;
};

struct rbjson_view {
    rbjson_doc *doc;
    rbjson_value *value;
    rbjson_view *next;
    rbjson_view **link;
    unsigned enclosing_depth;
    rbjson_value *cursor;
    size_t cursor_index;
    unsigned long cursor_revision;
};

static rbjson_value default_null = { YYJSON_TYPE_NULL, { 0 }, NULL };
static rbjson_view default_view = { NULL, &default_null, NULL, NULL, 0, NULL, 0, 0 };
static int measure_copy(rbjson_value *value, unsigned levels, size_t *remaining);

static void error_set(rbjson_error *error, size_t offset, const char *message)
{
    if (!error) return;
    error->offset = offset;
    if (!message) message = "Unknown JSON error";
    strncpy(error->message, message, sizeof(error->message) - 1);
    error->message[sizeof(error->message) - 1] = 0;
}

static rbjson_doc *own_tree(yyjson_mut_doc *tree)
{
    rbjson_doc *doc;
    size_t remaining = (size_t)-1;
    if (!tree) return NULL;
    doc = NULL;
    if (measure_copy(yyjson_mut_doc_get_root(tree), RBJSON_MAX_DEPTH, &remaining) &&
        remaining >= RBJSON_MAX_EDIT_BYTES) {
        doc = (rbjson_doc *)malloc(sizeof(*doc));
    }
    if (!doc) {
        yyjson_mut_doc_free(tree);
        return NULL;
    }
    doc->tree = tree;
    doc->borrowed_input = NULL;
    doc->references = 1;
    doc->views = NULL;
    doc->storage_used = (size_t)-1 - remaining;
    doc->storage_limit = doc->storage_used + RBJSON_MAX_EDIT_BYTES;
    doc->revision = 0;
    doc->can_reclaim = 0;
    doc->has_detached_views = 0;
    return doc;
}

static rbjson_doc *own_root(yyjson_mut_doc *tree, yyjson_mut_val *root)
{
    if (!root) {
        yyjson_mut_doc_free(tree);
        return NULL;
    }
    yyjson_mut_doc_set_root(tree, root);
    return own_tree(tree);
}

/* A preflight bound: yyjson remains responsible for syntax and UTF-8 validation. */
static int depth_ok(const char *bytes, size_t length, size_t *bad_offset)
{
    size_t i;
    unsigned depth = 0;
    int quoted = 0;
    int escaped = 0;
    for (i = 0; i < length; ++i) {
        unsigned char c = (unsigned char)bytes[i];
        if (quoted) {
            if (escaped) escaped = 0;
            else if (c == '\\') escaped = 1;
            else if (c == '"') quoted = 0;
        } else if (c == '"') {
            quoted = 1;
        } else if (c == '{' || c == '[') {
            ++depth;
            if (depth > RBJSON_MAX_DEPTH) {
                if (bad_offset) *bad_offset = i;
                return 0;
            }
        } else if ((c == '}' || c == ']') && depth) {
            --depth;
        }
    }
    return 1;
}

static size_t decoded_text_size(yyjson_doc *doc)
{
    /* The immutable yyjson tree stores all its values and keys in order. */
    yyjson_val *values = yyjson_doc_get_root(doc);
    size_t count = yyjson_doc_get_val_count(doc);
    size_t bytes = 0;
    size_t i;
    for (i = 0; i < count; ++i) {
        if (yyjson_is_str(values + i) || yyjson_is_raw(values + i))
            bytes += yyjson_get_len(values + i) + 1;
    }
    return bytes;
}

static yyjson_mut_val *copy_borrowing_text(yyjson_mut_doc *tree, yyjson_val *value)
{
    if (yyjson_is_arr(value)) {
        yyjson_mut_val *array = yyjson_mut_arr(tree);
        yyjson_arr_iter iter = yyjson_arr_iter_with(value);
        yyjson_val *child;
        if (!array) return NULL;
        while ((child = yyjson_arr_iter_next(&iter)) != NULL) {
            yyjson_mut_val *copy = copy_borrowing_text(tree, child);
            if (!copy || !yyjson_mut_arr_append(array, copy)) return NULL;
        }
        return array;
    }
    if (yyjson_is_obj(value)) {
        yyjson_mut_val *object = yyjson_mut_obj(tree);
        yyjson_obj_iter iter = yyjson_obj_iter_with(value);
        yyjson_val *key;
        if (!object) return NULL;
        while ((key = yyjson_obj_iter_next(&iter)) != NULL) {
            yyjson_mut_val *copy_key = yyjson_mut_strn(tree, yyjson_get_str(key), yyjson_get_len(key));
            yyjson_mut_val *copy = copy_borrowing_text(tree, yyjson_obj_iter_get_val(key));
            if (!copy_key || !copy || !yyjson_mut_obj_add(object, copy_key, copy)) return NULL;
        }
        return object;
    }
    if (yyjson_is_str(value)) return yyjson_mut_strn(tree, yyjson_get_str(value), yyjson_get_len(value));
    if (yyjson_is_raw(value)) return yyjson_mut_rawn(tree, yyjson_get_raw(value), yyjson_get_len(value));
    return yyjson_val_mut_copy(tree, value);
}

static yyjson_mut_doc *copy_large_input(yyjson_doc *parsed, size_t text_bytes, int borrow)
{
    yyjson_mut_doc *tree = yyjson_mut_doc_new(NULL);
    yyjson_val *source = yyjson_doc_get_root(parsed);
    yyjson_mut_val *root;
    if (!tree) return NULL;
    yyjson_mut_doc_set_val_pool_size(tree, yyjson_doc_get_val_count(parsed));
    if (!borrow && text_bytes) yyjson_mut_doc_set_str_pool_size(tree, text_bytes);
    root = borrow ? copy_borrowing_text(tree, source) : yyjson_val_mut_copy(tree, source);
    if (!root) {
        yyjson_mut_doc_free(tree);
        return NULL;
    }
    yyjson_mut_doc_set_root(tree, root);
    /* The large initial reservation is only for copying the parsed tree. */
    yyjson_mut_doc_set_val_pool_size(tree, 16);
    yyjson_mut_doc_set_str_pool_size(tree, 256);
    return tree;
}

rbjson_doc *rbjson_parse(const char *bytes, size_t length, rbjson_error *error)
{
    yyjson_doc *parsed;
    yyjson_mut_doc *tree = NULL;
    yyjson_read_err read_error;
    rbjson_doc *doc;
    char *input;
    int borrow = 0;
    size_t bad_offset = 0;
    error_set(error, 0, "");
    if (!bytes || !length) {
        error_set(error, 0, "JSON input is empty");
        return NULL;
    }
    if (length > RBJSON_MAX_INPUT_BYTES) {
        error_set(error, RBJSON_MAX_INPUT_BYTES, "JSON input exceeds 1 MiB");
        return NULL;
    }
    if (!depth_ok(bytes, length, &bad_offset)) {
        error_set(error, bad_offset, "JSON nesting exceeds 64 levels");
        return NULL;
    }
    input = (char *)malloc(length + YYJSON_PADDING_SIZE);
    if (!input) {
        error_set(error, 0, "Out of memory buffering JSON input");
        return NULL;
    }
    memcpy(input, bytes, length);
    memset(input + length, 0, YYJSON_PADDING_SIZE);
    parsed = yyjson_read_opts(input, length, YYJSON_READ_NUMBER_AS_RAW | YYJSON_READ_INSITU,
                              NULL, &read_error);
    if (!parsed) {
        error_set(error, read_error.pos, read_error.msg);
        free(input);
        return NULL;
    }
    if (length >= 65536U) {
        size_t text_bytes = decoded_text_size(parsed);
        /* Retain the decoded input only when little of it would go unused. */
        borrow = length - 4096U <= text_bytes;
        tree = copy_large_input(parsed, text_bytes, borrow);
    }
    if (!tree) {
        /* A fragmented heap can still have room for the ordinary chunks. */
        borrow = 0;
        tree = yyjson_doc_mut_copy(parsed, NULL);
    }
    yyjson_doc_free(parsed);
    doc = own_tree(tree);
    if (doc && borrow) doc->borrowed_input = input;
    else free(input);
    if (!doc) {
        error_set(error, 0, "Out of memory copying JSON document");
    }
    return doc;
}

rbjson_doc *rbjson_new_null(void)
{
    yyjson_mut_doc *tree = yyjson_mut_doc_new(NULL);
    return own_root(tree, yyjson_mut_null(tree));
}

rbjson_doc *rbjson_new_object(void)
{
    yyjson_mut_doc *tree = yyjson_mut_doc_new(NULL);
    return own_root(tree, yyjson_mut_obj(tree));
}

rbjson_doc *rbjson_new_array(void)
{
    yyjson_mut_doc *tree = yyjson_mut_doc_new(NULL);
    return own_root(tree, yyjson_mut_arr(tree));
}

rbjson_doc *rbjson_new_bool(int value)
{
    yyjson_mut_doc *tree = yyjson_mut_doc_new(NULL);
    return own_root(tree, yyjson_mut_bool(tree, value != 0));
}

rbjson_doc *rbjson_new_string(const char *bytes, size_t length, rbjson_error *error)
{
    yyjson_mut_doc *tree;
    rbjson_doc *doc;
    if (length > RBJSON_MAX_INPUT_BYTES) {
        error_set(error, RBJSON_MAX_INPUT_BYTES, "String exceeds 1 MiB");
        return NULL;
    }
    if (!rbjson_is_valid_utf8(bytes, length)) {
        error_set(error, 0, "String must contain valid UTF-8");
        return NULL;
    }
    tree = yyjson_mut_doc_new(NULL);
    doc = own_root(tree, yyjson_mut_strncpy(tree, bytes ? bytes : "", length));
    error_set(error, 0, doc ? "" : "Out of memory creating JSON string");
    return doc;
}

rbjson_doc *rbjson_new_number(const char *token, size_t length, rbjson_error *error)
{
    rbjson_doc *doc = rbjson_parse(token, length, error);
    rbjson_value *root;
    if (!doc) return NULL;
    root = rbjson_root(doc);
    if (!yyjson_mut_is_raw(root) || yyjson_mut_get_len(root) != length) {
        rbjson_release(doc);
        error_set(error, 0, "Expected one JSON number token");
        return NULL;
    }
    return doc;
}

static rbjson_doc *new_native_number(yyjson_val *number, rbjson_error *error)
{
    yyjson_mut_doc *tree;
    rbjson_doc *doc;
    size_t length;
    char *token = yyjson_val_write_opts(number, 0, NULL, &length, NULL);
    if (!token) {
        error_set(error, 0, "Could not write JSON number");
        return NULL;
    }
    tree = yyjson_mut_doc_new(NULL);
    doc = own_root(tree, yyjson_mut_rawncpy(tree, token, length));
    free(token);
    error_set(error, 0, doc ? "" : "Out of memory creating JSON number");
    return doc;
}

/* The yyjson setters inspect the existing tag before writing a number. */
rbjson_doc *rbjson_new_integer(long value, rbjson_error *error)
{
    yyjson_val number;
    memset(&number, 0, sizeof(number));
    yyjson_set_sint(&number, (int64_t)value);
    return new_native_number(&number, error);
}

rbjson_doc *rbjson_new_double(double value, rbjson_error *error)
{
    yyjson_val number;
    if (!(value >= -RBJSON_DOUBLE_MAX && value <= RBJSON_DOUBLE_MAX)) {
        error_set(error, 0, "JSON numbers must be finite");
        return NULL;
    }
    memset(&number, 0, sizeof(number));
    yyjson_set_real(&number, value);
    return new_native_number(&number, error);
}

rbjson_doc *rbjson_clone(rbjson_value *value)
{
    yyjson_mut_doc *tree;
    if (!value) return NULL;
    tree = yyjson_mut_doc_new(NULL);
    if (!tree) return NULL;
    return own_root(tree, yyjson_mut_val_mut_copy(tree, value));
}

void rbjson_release(rbjson_doc *doc)
{
    if (doc && --doc->references == 0) {
        yyjson_mut_doc_free(doc->tree);
        free(doc->borrowed_input);
        free(doc);
    }
}

rbjson_value *rbjson_root(rbjson_doc *doc)
{
    return doc ? yyjson_mut_doc_get_root(doc->tree) : NULL;
}

static rbjson_view *new_view(rbjson_doc *doc, rbjson_value *value, unsigned depth)
{
    rbjson_view *view;
    if (!doc || !value) return NULL;
    view = (rbjson_view *)malloc(sizeof(*view));
    if (!view) return NULL;
    view->doc = doc;
    view->value = value;
    view->enclosing_depth = depth;
    view->cursor = NULL;
    view->cursor_index = 0;
    view->cursor_revision = 0;
    view->link = &doc->views;
    view->next = doc->views;
    if (view->next) view->next->link = &view->next;
    doc->views = view;
    ++doc->references;
    return view;
}

rbjson_view *rbjson_null_view(void)
{
    return &default_view;
}

rbjson_view *rbjson_root_view(rbjson_doc *doc)
{
    return new_view(doc, rbjson_root(doc), 0);
}

rbjson_view *rbjson_child_view(rbjson_view *parent, rbjson_value *value)
{
    return parent ? new_view(parent->doc, value, parent->enclosing_depth + 1) : NULL;
}

void rbjson_release_view(rbjson_view *view)
{
    rbjson_doc *doc;
    if (!view || view == &default_view) return;
    doc = view->doc;
    *view->link = view->next;
    if (view->next) view->next->link = view->link;
    if (doc->has_detached_views) doc->can_reclaim = 1;
    free(view);
    rbjson_release(doc);
}

rbjson_value *rbjson_view_value(rbjson_view *view)
{
    return view ? view->value : NULL;
}

rbjson_value *rbjson_get_key(rbjson_value *value, const char *key, size_t length)
{
    return value && key ? yyjson_mut_obj_getn(value, key, length) : NULL;
}

/* A mutation through any alias invalidates cursors for the document.
   Compaction also invalidates them because it moves the native nodes. */
static void advance_revision(rbjson_doc *doc)
{
    rbjson_view *view;
    if (++doc->revision == 0) {
        for (view = doc->views; view; view = view->next) view->cursor = NULL;
    }
}

static rbjson_value *indexed_entry(rbjson_view *view, long index, int object)
{
    rbjson_value *container = rbjson_view_value(view);
    rbjson_value *entry;
    size_t count = object ? yyjson_mut_obj_size(container) : yyjson_mut_arr_size(container);
    size_t offset = 0;
    if (index < 0 || (size_t)index >= count) return NULL;
    if (view->cursor_revision == view->doc->revision && view->cursor &&
        view->cursor_index <= (size_t)index) {
        entry = view->cursor;
        offset = view->cursor_index;
    } else if (object) {
        yyjson_mut_obj_iter iter = yyjson_mut_obj_iter_with(container);
        entry = yyjson_mut_obj_iter_next(&iter);
    } else {
        entry = yyjson_mut_arr_get_first(container);
    }
    for (; offset < (size_t)index; ++offset) {
        entry = entry->next;
        if (object) entry = entry->next; /* Object keys and values alternate. */
    }
    view->cursor = entry;
    view->cursor_index = offset;
    view->cursor_revision = view->doc->revision;
    return entry;
}

rbjson_value *rbjson_get_index(rbjson_view *array, long index)
{
    return indexed_entry(array, index, 0);
}

size_t rbjson_count(rbjson_value *value)
{
    if (yyjson_mut_is_arr(value)) return yyjson_mut_arr_size(value);
    if (yyjson_mut_is_obj(value)) return yyjson_mut_obj_size(value);
    return 0;
}

const char *rbjson_key_at(rbjson_view *object, long index, size_t *length)
{
    return rbjson_string_bytes(indexed_entry(object, index, 1), length);
}

rbjson_value *rbjson_member_at(rbjson_view *object, long index)
{
    rbjson_value *key = indexed_entry(object, index, 1);
    return key ? yyjson_mut_obj_iter_get_val(key) : NULL;
}

int rbjson_has_key(rbjson_value *value, const char *key, size_t length)
{
    return rbjson_get_key(value, key, length) != NULL;
}

int rbjson_is_null(rbjson_value *value)
{
    return value && yyjson_mut_is_null(value);
}

/* Reject overlong sequences, surrogate code points and values beyond U+10FFFF. */
int rbjson_is_valid_utf8(const char *bytes, size_t length)
{
    size_t i = 0;
    if (!bytes && length) return 0;
    while (i < length) {
        unsigned char a = (unsigned char)bytes[i++];
        unsigned char b, c, d;
        if (a < 0x80) continue;
        if (a < 0xC2 || a > 0xF4 || i >= length) return 0;
        b = (unsigned char)bytes[i++];
        if (b < 0x80 || b > 0xBF) return 0;
        if (a < 0xE0) continue;
        if (i >= length) return 0;
        c = (unsigned char)bytes[i++];
        if (c < 0x80 || c > 0xBF || (a == 0xE0 && b < 0xA0) ||
            (a == 0xED && b > 0x9F)) return 0;
        if (a < 0xF0) continue;
        if (i >= length) return 0;
        d = (unsigned char)bytes[i++];
        if (d < 0x80 || d > 0xBF || (a == 0xF0 && b < 0x90) ||
            (a == 0xF4 && b > 0x8F)) return 0;
    }
    return 1;
}

const char *rbjson_string_bytes(rbjson_value *value, size_t *length)
{
    if (length) *length = 0;
    if (!value || !yyjson_mut_is_str(value)) return NULL;
    if (length) *length = yyjson_mut_get_len(value);
    return yyjson_mut_get_str(value);
}

const char *rbjson_number_bytes(rbjson_value *value, size_t *length)
{
    if (length) *length = 0;
    if (!value || !yyjson_mut_is_raw(value)) return NULL;
    if (length) *length = yyjson_mut_get_len(value);
    return yyjson_mut_get_raw(value);
}

const char *rbjson_kind(rbjson_value *value)
{
    if (!value) return "missing";
    if (yyjson_mut_is_raw(value)) return "number";
    return yyjson_mut_get_type_desc(value);
}

rbjson_type rbjson_get_type(rbjson_value *value)
{
    switch (yyjson_mut_get_type(value)) {
        case YYJSON_TYPE_NULL: return RBJSON_NULL;
        case YYJSON_TYPE_OBJ: return RBJSON_OBJECT;
        case YYJSON_TYPE_ARR: return RBJSON_ARRAY;
        case YYJSON_TYPE_STR: return RBJSON_STRING;
        case YYJSON_TYPE_RAW: return RBJSON_NUMBER;
        case YYJSON_TYPE_BOOL: return RBJSON_BOOLEAN;
        default: return RBJSON_MISSING;
    }
}

int rbjson_get_bool(rbjson_value *value)
{
    return yyjson_mut_get_bool(value);
}

static long read_decimal_exponent(const char *text, size_t length)
{
    const unsigned long limit = (unsigned long)RBJSON_MAX_INPUT_BYTES + 10;
    unsigned long magnitude = 0;
    int negative = text[0] == '-';
    size_t i;
    for (i = (size_t)(negative || text[0] == '+'); i < length; ++i) {
        unsigned long digit = (unsigned long)(text[i] - '0');
        /* Beyond this exponent, even the longest allowed significand
           cannot bring a nonzero value back into the Integer range. */
        if (magnitude > (limit - digit) / 10) {
            magnitude = limit;
            break;
        }
        magnitude = magnitude * 10 + digit;
    }
    return negative ? -(long)magnitude : (long)magnitude;
}

int rbjson_try_integer(rbjson_value *value, long *result)
{
    const char *token;
    size_t length, i;
    unsigned long magnitude = 0;
    unsigned long limit;
    long fraction = 0;
    long zeroes = 0;
    int decimal = 0;
    int negative;
    token = rbjson_number_bytes(value, &length);
    if (!token || !result || !length) return 0;
    negative = token[0] == '-';
    limit = negative ? 2147483648UL : 2147483647UL;
    for (i = (size_t)negative; i < length; ++i) {
        char c = token[i];
        unsigned long digit;
        if (c == 'e' || c == 'E') break;
        if (c == '.') {
            decimal = 1;
            continue;
        }
        if (c < '0' || c > '9') return 0;
        if (decimal) ++fraction;
        digit = (unsigned long)(c - '0');
        if (!digit) {
            if (magnitude) ++zeroes;
            continue;
        }
        while (zeroes > 0) {
            if (magnitude > limit / 10) return 0;
            magnitude *= 10;
            --zeroes;
        }
        if (magnitude > (limit - digit) / 10) return 0;
        magnitude = magnitude * 10 + digit;
    }
    if (magnitude) {
        long exponent = i < length
            ? read_decimal_exponent(token + i + 1, length - i - 1) : 0;
        /* Only trailing zeroes can be removed without rounding. */
        zeroes += exponent - fraction;
        if (zeroes < 0) return 0;
        while (zeroes-- > 0) {
            if (magnitude > limit / 10) return 0;
            magnitude *= 10;
        }
    }
    *result = negative && magnitude ? -(long)(magnitude - 1) - 1 : (long)magnitude;
    return 1;
}

int rbjson_try_double(rbjson_value *value, double *result)
{
    const char *token, *end;
    size_t length;
    yyjson_val decoded;
    double number;
    token = rbjson_number_bytes(value, &length);
    if (!token || !result) return 0;
    end = yyjson_read_number(token, &decoded, 0, NULL, NULL);
    if (end != token + length) return 0;
    number = yyjson_get_num(&decoded);
    if (!(number >= -RBJSON_DOUBLE_MAX && number <= RBJSON_DOUBLE_MAX)) return 0;
    *result = number;
    return 1;
}

static int charge(size_t *remaining, size_t cost)
{
    if (cost > *remaining) return 0;
    *remaining -= cost;
    return 1;
}

static int charge_string(size_t *remaining, size_t length)
{
    return charge(remaining, sizeof(yyjson_mut_val) + 1) &&
           charge(remaining, length);
}

/* The mutable pool keeps old nodes alive for outstanding views. Account for
   both value slots and string copies, and reject deep copies before allocating. */
static int measure_copy(rbjson_value *value, unsigned levels, size_t *remaining)
{
    yyjson_mut_arr_iter array;
    yyjson_mut_obj_iter object;
    yyjson_mut_val *child;
    switch (yyjson_mut_get_type(value)) {
        case YYJSON_TYPE_STR:
        case YYJSON_TYPE_RAW:
            return charge_string(remaining, yyjson_mut_get_len(value));
        case YYJSON_TYPE_ARR:
            if (!levels || !charge(remaining, sizeof(yyjson_mut_val))) return 0;
            array = yyjson_mut_arr_iter_with(value);
            while ((child = yyjson_mut_arr_iter_next(&array)) != NULL) {
                if (!measure_copy(child, levels - 1, remaining)) return 0;
            }
            return 1;
        case YYJSON_TYPE_OBJ:
            if (!levels || !charge(remaining, sizeof(yyjson_mut_val))) return 0;
            object = yyjson_mut_obj_iter_with(value);
            while ((child = yyjson_mut_obj_iter_next(&object)) != NULL) {
                if (!charge_string(remaining, yyjson_mut_get_len(child)) ||
                    !measure_copy(yyjson_mut_obj_iter_get_val(child),
                                  levels - 1, remaining)) return 0;
            }
            return 1;
        default:
            return charge(remaining, sizeof(yyjson_mut_val));
    }
}

struct relocation {
    rbjson_value *original;
    rbjson_value *replacement;
};

struct view_map {
    struct relocation *entries;
    size_t mask;
};

struct replacement {
    rbjson_value *container;
    const char *key;
    size_t key_length;
    size_t index;
    const char *text;
    size_t text_length;
    rbjson_value *value;
    size_t cost;
};

struct arena_copy {
    yyjson_mut_doc *tree;
    struct view_map views;
    const struct replacement *edit;
    size_t remaining;
    rbjson_result error;
};

static struct relocation *view_entry(struct view_map *map, rbjson_value *value)
{
    size_t address = (size_t)value >> 2;
    size_t index = (address ^ (address >> 9)) & map->mask;
    while (map->entries[index].original && map->entries[index].original != value)
        index = (index + 1) & map->mask;
    return &map->entries[index];
}

static int make_view_map(rbjson_doc *doc, struct view_map *map)
{
    rbjson_view *view;
    size_t count = 0;
    size_t capacity = 4;
    for (view = doc->views; view; view = view->next) ++count;
    while (capacity / 2 < count) {
        if (capacity > (size_t)-1 / (2 * sizeof(*map->entries))) return 0;
        capacity *= 2;
    }
    map->entries = (struct relocation *)malloc(capacity * sizeof(*map->entries));
    if (!map->entries) return 0;
    map->mask = capacity - 1;
    memset(map->entries, 0, capacity * sizeof(*map->entries));
    for (view = doc->views; view; view = view->next)
        view_entry(map, view->value)->original = view->value;
    return 1;
}

static rbjson_value *copy_with_views(struct arena_copy *arena, rbjson_value *value);

static rbjson_value *copy_replacement(struct arena_copy *arena,
                                     const struct replacement *edit)
{
    if (!charge(&arena->remaining, edit->cost)) {
        arena->error = RBJSON_STORAGE_LIMIT;
        return NULL;
    }
    return edit->text ? yyjson_mut_strncpy(arena->tree, edit->text, edit->text_length)
                      : yyjson_mut_val_mut_copy(arena->tree, edit->value);
}

static rbjson_value *copy_array(struct arena_copy *arena, rbjson_value *value,
                                const struct replacement *edit)
{
    rbjson_value *copy = yyjson_mut_arr(arena->tree);
    yyjson_mut_arr_iter iter = yyjson_mut_arr_iter_with(value);
    rbjson_value *child;
    size_t index = 0;
    if (!copy) return NULL;
    while ((child = yyjson_mut_arr_iter_next(&iter)) != NULL) {
        rbjson_value *item = edit && index == edit->index
            ? copy_replacement(arena, edit) : copy_with_views(arena, child);
        if (!item || !yyjson_mut_arr_append(copy, item)) return NULL;
        ++index;
    }
    return copy;
}

static rbjson_value *copy_object(struct arena_copy *arena, rbjson_value *value,
                                 const struct replacement *edit)
{
    rbjson_value *copy = yyjson_mut_obj(arena->tree);
    yyjson_mut_obj_iter iter = yyjson_mut_obj_iter_with(value);
    rbjson_value *key;
    int replaced = 0;
    if (!copy) return NULL;
    while ((key = yyjson_mut_obj_iter_next(&iter)) != NULL) {
        size_t length = yyjson_mut_get_len(key);
        const char *bytes = yyjson_mut_get_str(key);
        rbjson_value *entry, *key_copy;
        if (edit && length == edit->key_length && !memcmp(bytes, edit->key, length)) {
            /* Match obj_put: replace the first member and remove later matches. */
            if (replaced) continue;
            replaced = 1;
            entry = copy_replacement(arena, edit);
        } else {
            if (!charge_string(&arena->remaining, length)) {
                arena->error = RBJSON_STORAGE_LIMIT;
                return NULL;
            }
            entry = copy_with_views(arena, yyjson_mut_obj_iter_get_val(key));
        }
        if (!entry) return NULL;
        key_copy = yyjson_mut_strncpy(arena->tree, bytes, length);
        if (!key_copy || !yyjson_mut_obj_add(copy, key_copy, entry)) return NULL;
    }
    return copy;
}

static rbjson_value *copy_with_views(struct arena_copy *arena, rbjson_value *value)
{
    rbjson_value *copy;
    if (yyjson_mut_is_ctn(value)) {
        const struct replacement *edit = arena->edit;
        if (edit && edit->container != value) edit = NULL;
        if (!charge(&arena->remaining, sizeof(yyjson_mut_val))) goto over_limit;
        copy = yyjson_mut_is_arr(value) ? copy_array(arena, value, edit)
                                       : copy_object(arena, value, edit);
    } else {
        if (!measure_copy(value, RBJSON_MAX_DEPTH, &arena->remaining)) goto over_limit;
        copy = yyjson_mut_val_mut_copy(arena->tree, value);
    }
    if (copy) {
        struct relocation *entry = view_entry(&arena->views, value);
        if (entry->original) entry->replacement = copy;
    }
    return copy;

over_limit:
    arena->error = RBJSON_STORAGE_LIMIT;
    return NULL;
}

/* Apply a pending replacement only in the new arena. Copy held subtrees in
   depth order so held ancestors and descendants share a copy, even after an
   edit removes them from the root. Update the live views only on success. */
static rbjson_result compact(rbjson_doc *doc, const struct replacement *edit)
{
    struct arena_copy arena;
    yyjson_mut_doc *old_tree;
    rbjson_view *view;
    rbjson_value *root;
    unsigned depth;
    int detached = 0;
    if (edit && edit->cost > doc->storage_limit) return RBJSON_STORAGE_LIMIT;
    arena.edit = edit;
    arena.remaining = doc->storage_limit;
    arena.error = RBJSON_COMPACT_FAILED;
    if (!make_view_map(doc, &arena.views)) return RBJSON_COMPACT_FAILED;
    arena.tree = yyjson_mut_doc_new(NULL);
    if (!arena.tree) goto failure;
    root = copy_with_views(&arena, rbjson_root(doc));
    if (!root) goto failure;
    yyjson_mut_doc_set_root(arena.tree, root);
    for (depth = 0; depth <= RBJSON_MAX_DEPTH; ++depth) {
        for (view = doc->views; view; view = view->next) {
            if (view->enclosing_depth != depth ||
                view_entry(&arena.views, view->value)->replacement)
                continue;
            if (!copy_with_views(&arena, view->value)) goto failure;
            detached = 1;
        }
    }

    for (view = doc->views; view; view = view->next)
        view->value = view_entry(&arena.views, view->value)->replacement;
    old_tree = doc->tree;
    doc->tree = arena.tree;
    doc->storage_used = doc->storage_limit - arena.remaining;
    doc->can_reclaim = 0;
    doc->has_detached_views = detached;
    advance_revision(doc);
    free(arena.views.entries);
    yyjson_mut_doc_free(old_tree);
    free(doc->borrowed_input);
    doc->borrowed_input = NULL;
    return RBJSON_OK;

failure:
    yyjson_mut_doc_free(arena.tree);
    free(arena.views.entries);
    return arena.error;
}

static rbjson_result reserve_edit(rbjson_doc *doc, size_t cost)
{
    if (cost > doc->storage_limit - doc->storage_used) {
        rbjson_result result;
        if (cost > doc->storage_limit || !doc->can_reclaim) return RBJSON_STORAGE_LIMIT;
        result = compact(doc, NULL);
        if (result != RBJSON_OK) return result;
        if (cost > doc->storage_limit - doc->storage_used) return RBJSON_STORAGE_LIMIT;
    }
    doc->storage_used += cost;
    return RBJSON_OK;
}

static rbjson_result measure_item(rbjson_view *container, rbjson_view *item, size_t *remaining)
{
    if (!item) return RBJSON_INVALID_ITEM;
    if (container->enclosing_depth >= RBJSON_MAX_DEPTH ||
        !measure_copy(item->value, RBJSON_MAX_DEPTH - container->enclosing_depth - 1, remaining))
        return RBJSON_DEPTH_LIMIT;
    return RBJSON_OK;
}

static rbjson_result set_member(rbjson_view *object, const char *key, size_t key_length,
                               const char *text, size_t text_length, rbjson_view *item)
{
    rbjson_doc *doc;
    rbjson_value *key_value, *copy;
    size_t remaining = (size_t)-1;
    size_t cost, count;
    rbjson_result result;
    if (!yyjson_mut_is_obj(rbjson_view_value(object))) return RBJSON_EXPECT_OBJECT;
    if (!key || !rbjson_is_valid_utf8(key, key_length) ||
        (text && !rbjson_is_valid_utf8(text, text_length))) return RBJSON_INVALID_UTF8;
    if (!charge_string(&remaining, key_length)) return RBJSON_STORAGE_LIMIT;
    if (text) {
        if (!charge_string(&remaining, text_length)) return RBJSON_STORAGE_LIMIT;
    } else {
        result = measure_item(object, item, &remaining);
        if (result != RBJSON_OK) return result;
    }
    doc = object->doc;
    cost = (size_t)-1 - remaining;
    if (cost > doc->storage_limit - doc->storage_used &&
        yyjson_mut_obj_getn(object->value, key, key_length)) {
        struct replacement edit = {0};
        edit.container = object->value;
        edit.key = key;
        edit.key_length = key_length;
        edit.text = text;
        edit.text_length = text_length;
        edit.value = rbjson_view_value(item);
        edit.cost = cost;
        return compact(doc, &edit);
    }
    result = reserve_edit(doc, cost);
    if (result != RBJSON_OK) return result;

    count = yyjson_mut_obj_size(object->value);
    key_value = yyjson_mut_strncpy(doc->tree, key, key_length);
    copy = NULL;
    if (key_value) {
        copy = text ? yyjson_mut_strncpy(doc->tree, text, text_length)
                    : yyjson_mut_val_mut_copy(doc->tree, item->value);
    }
    if (!copy || !yyjson_mut_obj_put(object->value, key_value, copy)) {
        doc->can_reclaim = 1;
        return RBJSON_OUT_OF_MEMORY;
    }
    if (yyjson_mut_obj_size(object->value) <= count) doc->can_reclaim = 1;
    advance_revision(doc);
    return RBJSON_OK;
}

rbjson_result rbjson_set_string(rbjson_view *object, const char *key, size_t key_length,
                              const char *text, size_t text_length)
{
    if (!text) return RBJSON_INVALID_ITEM;
    return set_member(object, key, key_length, text, text_length, NULL);
}

rbjson_result rbjson_set_key_value(rbjson_view *object, const char *key,
                                 size_t key_length, rbjson_view *item)
{
    return set_member(object, key, key_length, NULL, 0, item);
}

static rbjson_result set_element(rbjson_view *array, long index, rbjson_view *item, int replace)
{
    rbjson_doc *doc;
    rbjson_value *copy;
    size_t remaining = (size_t)-1;
    size_t cost, count;
    int updated;
    rbjson_result result;
    if (!yyjson_mut_is_arr(rbjson_view_value(array))) return RBJSON_EXPECT_ARRAY;
    count = yyjson_mut_arr_size(array->value);
    if (index < 0 || (size_t)index > count || (replace && (size_t)index == count))
        return RBJSON_BAD_INDEX;
    result = measure_item(array, item, &remaining);
    if (result != RBJSON_OK) return result;
    doc = array->doc;
    cost = (size_t)-1 - remaining;
    if (replace && cost > doc->storage_limit - doc->storage_used) {
        struct replacement edit = {0};
        edit.container = array->value;
        edit.index = (size_t)index;
        edit.value = item->value;
        edit.cost = cost;
        return compact(doc, &edit);
    }
    result = reserve_edit(doc, cost);
    if (result != RBJSON_OK) return result;
    copy = yyjson_mut_val_mut_copy(doc->tree, item->value);
    updated = copy && (replace ? yyjson_mut_arr_replace(array->value, (size_t)index, copy) != NULL
                               : yyjson_mut_arr_insert(array->value, copy, (size_t)index));
    if (replace || !updated) doc->can_reclaim = 1;
    if (updated) advance_revision(doc);
    return updated ? RBJSON_OK : RBJSON_OUT_OF_MEMORY;
}

rbjson_result rbjson_set_index_value(rbjson_view *array, long index, rbjson_view *item)
{
    return set_element(array, index, item, 1);
}

rbjson_result rbjson_insert(rbjson_view *array, long index, rbjson_view *item)
{
    return set_element(array, index, item, 0);
}

rbjson_result rbjson_remove_key(rbjson_view *object, const char *key, size_t length)
{
    if (!yyjson_mut_is_obj(rbjson_view_value(object))) return RBJSON_EXPECT_OBJECT;
    if (!key || !rbjson_is_valid_utf8(key, length)) return RBJSON_INVALID_UTF8;
    if (!yyjson_mut_obj_remove_keyn(object->value, key, length)) return RBJSON_MISSING_KEY;
    object->doc->can_reclaim = 1;
    advance_revision(object->doc);
    return RBJSON_OK;
}

rbjson_result rbjson_remove_index(rbjson_view *array, long index)
{
    if (!yyjson_mut_is_arr(rbjson_view_value(array))) return RBJSON_EXPECT_ARRAY;
    if (index < 0 || !yyjson_mut_arr_remove(array->value, (size_t)index)) return RBJSON_BAD_INDEX;
    array->doc->can_reclaim = 1;
    advance_revision(array->doc);
    return RBJSON_OK;
}

rbjson_result rbjson_clear(rbjson_view *container)
{
    rbjson_value *value = rbjson_view_value(container);
    size_t count = rbjson_count(value);
    if (!yyjson_mut_arr_clear(value) && !yyjson_mut_obj_clear(value))
        return RBJSON_EXPECT_CONTAINER;
    if (count) {
        container->doc->can_reclaim = 1;
        advance_revision(container->doc);
    }
    return RBJSON_OK;
}

const char *rbjson_result_message(rbjson_result result)
{
    switch (result) {
        case RBJSON_OK: return "";
        case RBJSON_EXPECT_OBJECT: return "This operation requires a JSON object";
        case RBJSON_EXPECT_ARRAY: return "This operation requires a JSON array";
        case RBJSON_EXPECT_CONTAINER: return "This operation requires an object or array";
        case RBJSON_INVALID_ITEM: return "Invalid JSON value for this edit";
        case RBJSON_INVALID_UTF8: return "JSON keys and strings must contain valid UTF-8";
        case RBJSON_BAD_INDEX: return "JSON array index is out of range";
        case RBJSON_MISSING_KEY: return "JSON object key was not found";
        case RBJSON_DEPTH_LIMIT: return "Edit would exceed 64 levels of JSON nesting";
        case RBJSON_STORAGE_LIMIT: return "Live JSON storage limit exceeded";
        case RBJSON_COMPACT_FAILED: return "Could not reclaim JSON edit storage";
        case RBJSON_OUT_OF_MEMORY: return "Out of memory for JSON operation";
        case RBJSON_WRITE_FAILED: return "Could not serialize JSON value";
        case RBJSON_OUTPUT_LIMIT: return "JSON output exceeds 2 MiB";
    }
    return "Unknown JSON error";
}

char *rbjson_write(rbjson_value *value, int pretty, size_t *length, rbjson_result *result)
{
    yyjson_write_flag flags = pretty ? YYJSON_WRITE_PRETTY_TWO_SPACES : 0;
    yyjson_write_err error;
    char *output;
    size_t count = 0;
    if (length) *length = 0;
    if (result) *result = RBJSON_WRITE_FAILED;
    if (!value) return NULL;
    output = yyjson_mut_val_write_opts(value, flags, NULL, &count, &error);
    if (!output) {
        if (result && error.code == YYJSON_WRITE_ERROR_MEMORY_ALLOCATION)
            *result = RBJSON_OUT_OF_MEMORY;
        return NULL;
    }
    if (count > RBJSON_MAX_OUTPUT_BYTES) {
        free(output);
        if (result) *result = RBJSON_OUTPUT_LIMIT;
        return NULL;
    }
    if (length) *length = count;
    if (result) *result = RBJSON_OK;
    return output;
}

void rbjson_free_text(char *text)
{
    free(text);
}
