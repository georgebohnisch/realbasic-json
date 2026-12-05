#include "json_core.h"
#ifdef NDEBUG
#error Run host_core with assertions enabled
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void expect_output(rbjson_value *value, const char *expected)
{
    size_t length;
    char *out = rbjson_write(value, 0, &length, NULL);
    assert(out && length == strlen(expected) && !strcmp(out, expected));
    rbjson_free_text(out);
}

static rbjson_view *owned_view(rbjson_doc *doc)
{
    rbjson_view *view = rbjson_root_view(doc);
    rbjson_release(doc);
    assert(view);
    return view;
}

static void check_integer_token(const char *token, int valid, long expected)
{
    rbjson_error error;
    rbjson_doc *doc = rbjson_new_number(token, strlen(token), &error);
    long integer = 99;
    assert(doc);
    assert(rbjson_try_integer(rbjson_root(doc), &integer) == valid);
    assert(integer == (valid ? expected : 99));
    expect_output(rbjson_root(doc), token);
    rbjson_release(doc);
}

static void check_numeric_conversions(void)
{
    rbjson_error error;
    rbjson_doc *doc = rbjson_new_integer(-2147483647L - 1, &error);
    long integer;
    double real;
    assert(doc && rbjson_try_integer(rbjson_root(doc), &integer));
    assert(integer == -2147483647L - 1);
    expect_output(rbjson_root(doc), "-2147483648");
    rbjson_release(doc);

    doc = rbjson_new_double(1.25, &error);
    assert(doc && rbjson_try_double(rbjson_root(doc), &real) && real == 1.25);
    assert(!rbjson_try_integer(rbjson_root(doc), &integer));
    expect_output(rbjson_root(doc), "1.25");
    rbjson_release(doc);

    doc = rbjson_new_double(5.0, &error);
    assert(doc && rbjson_try_integer(rbjson_root(doc), &integer) && integer == 5);
    expect_output(rbjson_root(doc), "5.0");
    rbjson_release(doc);

    check_integer_token("0.001e3", 1, 1);
    check_integer_token("10.000e-1", 1, 1);
    check_integer_token("120000e-3", 1, 120);
    check_integer_token("2.147483647e9", 1, 2147483647L);
    check_integer_token("-2147483648.000", 1, -2147483647L - 1);
    check_integer_token("-0.0e99999999999", 1, 0);
    check_integer_token("1.0000000000000000001", 0, 0);
    check_integer_token("2147483648.0", 0, 0);
    check_integer_token("-2147483649e0", 0, 0);
    check_integer_token("1e-99999999999", 0, 0);
    check_integer_token("9e99999999999", 0, 0);

    doc = rbjson_new_number("1e999", 5, &error);
    assert(doc && rbjson_get_type(rbjson_root(doc)) == RBJSON_NUMBER);
    assert(!rbjson_try_double(rbjson_root(doc), &real) && real == 1.25);
    expect_output(rbjson_root(doc), "1e999");
    rbjson_release(doc);

    doc = rbjson_new_number("9007199254740993", 16, &error);
    assert(doc && !rbjson_try_integer(rbjson_root(doc), &integer));
    expect_output(rbjson_root(doc), "9007199254740993");
    rbjson_release(doc);
    assert(!rbjson_new_number("01", 2, &error) && error.message[0]);
    assert(!rbjson_new_number(" true ", 6, &error) && error.message[0]);
    assert(!rbjson_new_number("1 ", 2, &error) && error.message[0]);
    assert(!rbjson_new_double(HUGE_VAL, &error) && error.message[0]);
}

static void check_construction_and_edits(void)
{
    rbjson_error error;
    rbjson_view *doc = owned_view(rbjson_new_object());
    rbjson_view *items = owned_view(rbjson_new_array());
    rbjson_view *boolean = owned_view(rbjson_new_bool(1));
    rbjson_view *null = rbjson_null_view();
    rbjson_view *string = owned_view(rbjson_new_string("A\0B", 3, &error));
    rbjson_doc *clone;
    rbjson_view *view;
    assert(rbjson_get_type(rbjson_view_value(doc)) == RBJSON_OBJECT);
    assert(rbjson_get_type(rbjson_view_value(items)) == RBJSON_ARRAY);
    assert(rbjson_get_bool(rbjson_view_value(boolean)) && rbjson_is_null(rbjson_view_value(null)));
    assert(!rbjson_new_string("\xFF", 1, &error) && error.message[0]);
    assert(rbjson_insert(items, 0, null) == RBJSON_OK);
    assert(rbjson_insert(items, 0, boolean) == RBJSON_OK);
    assert(rbjson_count(rbjson_view_value(items)) == 2);
    assert(rbjson_insert(items, 3, null) == RBJSON_BAD_INDEX);
    assert(rbjson_set_index_value(items, 1, string) == RBJSON_OK);
    assert(rbjson_set_key_value(doc, "items", 5, items) == RBJSON_OK);
    assert(rbjson_remove_index(items, 0) == RBJSON_OK);
    expect_output(rbjson_view_value(doc), "{\"items\":[true,\"A\\u0000B\"]}");

    view = rbjson_child_view(doc, rbjson_get_key(rbjson_view_value(doc), "items", 5));
    assert(view);
    clone = rbjson_clone(rbjson_view_value(view));
    assert(clone && rbjson_clear(view) == RBJSON_OK);
    expect_output(rbjson_root(clone), "[true,\"A\\u0000B\"]");
    expect_output(rbjson_view_value(doc), "{\"items\":[]}");
    assert(rbjson_remove_key(doc, "items", 5) == RBJSON_OK);
    assert(rbjson_remove_key(doc, "items", 5) == RBJSON_MISSING_KEY);
    expect_output(rbjson_view_value(view), "[]");
    expect_output(rbjson_view_value(doc), "{}");
    rbjson_release_view(doc);
    rbjson_release_view(items);
    rbjson_release_view(boolean);
    rbjson_release_view(string);
    rbjson_release_view(view);
    rbjson_release(clone);
}

static void check_members_and_limits(void)
{
    const char input[] = "{\"\":false,\"x\":1,\"x\":2}";
    char deep[2 * RBJSON_MAX_DEPTH];
    rbjson_error error;
    rbjson_view *doc = owned_view(rbjson_parse(input, sizeof(input) - 1, &error));
    rbjson_view *source = owned_view(rbjson_new_array());
    rbjson_view *inner, *child;
    rbjson_value *root;
    const char *key;
    size_t length, i;
    root = rbjson_view_value(doc);
    assert(rbjson_count(root) == 3);
    key = rbjson_key_at(doc, 0, &length);
    assert(key && length == 0 && !*key);
    assert(!rbjson_key_at(doc, 3, &length) && length == 0);
    expect_output(rbjson_get_key(root, "x", 1), "1");
    expect_output(rbjson_member_at(doc, 2), "2");
    assert(rbjson_remove_key(doc, "x", 1) == RBJSON_OK);
    assert(rbjson_count(rbjson_view_value(doc)) == 1);
    rbjson_release_view(doc);

    memset(deep, '[', RBJSON_MAX_DEPTH);
    memset(deep + RBJSON_MAX_DEPTH, ']', RBJSON_MAX_DEPTH);
    inner = owned_view(rbjson_parse(deep, sizeof(deep), &error));
    for (i = 1; i < RBJSON_MAX_DEPTH; ++i) {
        child = rbjson_child_view(inner, rbjson_get_index(inner, 0));
        assert(child);
        rbjson_release_view(inner);
        inner = child;
    }
    assert(rbjson_insert(inner, 0, source) == RBJSON_DEPTH_LIMIT);
    assert(rbjson_insert(inner, 0, rbjson_null_view()) == RBJSON_OK);
    expect_output(rbjson_view_value(inner), "[null]");
    rbjson_release_view(inner);
    rbjson_release_view(source);
}

static void check_compaction_with_views(void)
{
    const char input[] = "{\"branch\":{\"items\":[{\"tag\":\"kept\"}]},\"seed\":true}";
    rbjson_error error;
    rbjson_view *doc = owned_view(rbjson_parse(input, sizeof(input) - 1, &error));
    rbjson_view *branch = rbjson_child_view(doc, rbjson_get_key(rbjson_view_value(doc), "branch", 6));
    rbjson_view *seed = rbjson_child_view(doc, rbjson_get_key(rbjson_view_value(doc), "seed", 4));
    rbjson_value *array = rbjson_get_key(rbjson_view_value(branch), "items", 5);
    rbjson_view *items = rbjson_child_view(branch, array);
    rbjson_view *alias = rbjson_child_view(branch, array);
    rbjson_view *leaf = rbjson_child_view(items, rbjson_get_index(items, 0));
    size_t i;
    assert(branch && seed && items && alias && leaf);
    assert(rbjson_remove_key(doc, "branch", 6) == RBJSON_OK);

    /* Both operands are in the arena being compacted. The leaf lives in
       the detached branch, and the seed is still attached to the root. */
    for (i = 0; i < 12000; ++i)
        assert(rbjson_set_key_value(leaf, "flag", 4, seed) == RBJSON_OK);
    assert(rbjson_insert(items, 1, rbjson_null_view()) == RBJSON_OK);
    assert(rbjson_count(rbjson_view_value(alias)) == 2);
    assert(rbjson_set_string(leaf, "tag", 3, "updated", 7) == RBJSON_OK);
    assert(rbjson_view_value(items) == rbjson_view_value(alias));
    expect_output(rbjson_view_value(branch), "{\"items\":[{\"tag\":\"updated\",\"flag\":true},null]}");
    expect_output(rbjson_view_value(doc), "{\"seed\":true}");
    rbjson_release_view(seed);
    rbjson_release_view(leaf);
    rbjson_release_view(items);
    rbjson_release_view(branch);
    rbjson_release_view(doc);
    assert(rbjson_remove_index(alias, 1) == RBJSON_OK);
    expect_output(rbjson_view_value(alias), "[{\"tag\":\"updated\",\"flag\":true}]");
    rbjson_release_view(alias);
}

static void check_storage_and_write_errors(void)
{
    size_t chunk = RBJSON_MAX_EDIT_BYTES / 2;
    size_t output_limit = RBJSON_MAX_OUTPUT_BYTES / 6 + 1;
    char *text = (char *)malloc(output_limit);
    rbjson_error error;
    rbjson_result result;
    rbjson_view *items = owned_view(rbjson_new_array());
    rbjson_view *item;
    rbjson_view *held;
    size_t length;
    assert(text);
    memset(text, 'x', chunk);
    item = owned_view(rbjson_new_string(text, chunk, &error));
    assert(rbjson_insert(items, 0, item) == RBJSON_OK);
    held = rbjson_child_view(items, rbjson_get_index(items, 0));
    assert(held);
    assert(rbjson_clear(items) == RBJSON_OK);
    assert(rbjson_insert(items, 0, item) == RBJSON_STORAGE_LIMIT);
    expect_output(rbjson_view_value(items), "[]");
    assert(rbjson_string_bytes(rbjson_view_value(held), &length) && length == chunk);
    rbjson_release_view(held);
    assert(rbjson_insert(items, 0, item) == RBJSON_OK);
    assert(rbjson_clear(items) == RBJSON_OK);
    assert(rbjson_insert(items, 0, item) == RBJSON_OK);
    rbjson_release_view(items);
    rbjson_release_view(item);

    memset(text, 0, output_limit);
    item = owned_view(rbjson_new_string(text, output_limit, &error));
    assert(!rbjson_write(rbjson_view_value(item), 0, &length, &result));
    assert(!length && result == RBJSON_OUTPUT_LIMIT);
    rbjson_release_view(item);
    free(text);
}

static void expect_string(rbjson_value *value, const char *expected, size_t expected_length)
{
    size_t length;
    const char *text = rbjson_string_bytes(value, &length);
    assert(text && length == expected_length && !memcmp(text, expected, length));
}

static void check_budget_replacements(void)
{
    const size_t chunk = RBJSON_MAX_EDIT_BYTES / 2;
    char *original = (char *)malloc(chunk);
    char *replacement = (char *)malloc(chunk);
    rbjson_error error;
    rbjson_view *object = owned_view(rbjson_new_object());
    rbjson_view *items = owned_view(rbjson_new_array());
    rbjson_view *original_item, *new_item, *held;
    rbjson_value *visible;
    assert(original && replacement);
    memset(original, 'x', chunk);
    memset(replacement, 'y', chunk);
    assert(rbjson_set_string(object, "slot", 4, original, chunk) == RBJSON_OK);
    visible = rbjson_get_key(rbjson_view_value(object), "slot", 4);
    held = rbjson_child_view(object, visible);
    assert(held);
    assert(rbjson_set_string(object, "slot", 4, replacement, chunk) == RBJSON_STORAGE_LIMIT);
    assert(rbjson_view_value(held) == rbjson_get_key(rbjson_view_value(object), "slot", 4));
    expect_string(rbjson_view_value(held), original, chunk);
    rbjson_release_view(held);
    assert(rbjson_set_string(object, "slot", 4, replacement, chunk) == RBJSON_OK);
    expect_string(rbjson_get_key(rbjson_view_value(object), "slot", 4), replacement, chunk);
    rbjson_release_view(object);

    original_item = owned_view(rbjson_new_string(original, chunk, &error));
    new_item = owned_view(rbjson_new_string(replacement, chunk, &error));
    assert(rbjson_insert(items, 0, rbjson_null_view()) == RBJSON_OK);
    assert(rbjson_insert(items, 1, original_item) == RBJSON_OK);
    assert(rbjson_insert(items, 2, rbjson_null_view()) == RBJSON_OK);
    held = rbjson_child_view(items, rbjson_get_index(items, 1));
    assert(held);
    assert(rbjson_set_index_value(items, 1, new_item) == RBJSON_STORAGE_LIMIT);
    assert(rbjson_view_value(held) == rbjson_get_index(items, 1));
    expect_string(rbjson_view_value(held), original, chunk);
    rbjson_release_view(held);
    assert(rbjson_set_index_value(items, 1, new_item) == RBJSON_OK);
    assert(rbjson_count(rbjson_view_value(items)) == 3);
    expect_string(rbjson_get_index(items, 1), replacement, chunk);
    assert(rbjson_is_null(rbjson_get_index(items, 0)) && rbjson_is_null(rbjson_get_index(items, 2)));
    rbjson_release_view(items);
    rbjson_release_view(new_item);
    rbjson_release_view(original_item);
    free(replacement);
    free(original);
}

static void check_budget_replacement_with_duplicate_key(void)
{
    const char start[] = "{\"before\":1,\"b\\u0000\":{\"old\":\"";
    const char end[] = "\",\"held\":\"kept\"},\"middle\":2,\"b\\u0000\":3,\"after\":4}";
    const size_t original_length = 8192;
    const size_t replacement_length = RBJSON_MAX_EDIT_BYTES + 1024;
    char *bytes = (char *)malloc(replacement_length);
    rbjson_error error;
    rbjson_view *doc, *branch, *held, *duplicate;
    const char *key;
    size_t key_length;
    assert(bytes);
    memcpy(bytes, start, sizeof(start) - 1);
    memset(bytes + sizeof(start) - 1, 'a', original_length);
    memcpy(bytes + sizeof(start) - 1 + original_length, end, sizeof(end) - 1);
    doc = owned_view(rbjson_parse(bytes, sizeof(start) + original_length + sizeof(end) - 2, &error));
    branch = rbjson_child_view(doc, rbjson_member_at(doc, 1));
    held = rbjson_child_view(branch, rbjson_get_key(rbjson_view_value(branch), "held", 4));
    duplicate = rbjson_child_view(doc, rbjson_member_at(doc, 3));
    assert(branch && held && duplicate);
    memset(bytes, 'b', replacement_length);
    key = rbjson_key_at(doc, 1, &key_length);
    assert(key && key_length == 2 && !memcmp(key, "b\0", 2));
    assert(rbjson_set_string(doc, key, key_length, bytes, replacement_length) == RBJSON_STORAGE_LIMIT);
    assert(rbjson_count(rbjson_view_value(doc)) == 5 && rbjson_member_at(doc, 1) == rbjson_view_value(branch));
    rbjson_release_view(branch);
    assert(rbjson_set_string(doc, key, key_length, bytes, replacement_length) == RBJSON_OK);
    assert(rbjson_count(rbjson_view_value(doc)) == 4);
    expect_output(rbjson_member_at(doc, 0), "1");
    expect_string(rbjson_member_at(doc, 1), bytes, replacement_length);
    expect_output(rbjson_member_at(doc, 2), "2");
    expect_output(rbjson_member_at(doc, 3), "4");
    expect_output(rbjson_view_value(held), "\"kept\"");
    expect_output(rbjson_view_value(duplicate), "3");
    rbjson_release_view(duplicate);
    rbjson_release_view(held);
    rbjson_release_view(doc);
    free(bytes);
}

static void check_indexed_views(void)
{
    const char input[] = "{\"list\":[1,2,3,4],\"object\":{\"a\":1,\"b\":2,\"a\":3,\"c\":4}}";
    rbjson_error error;
    rbjson_view *doc = owned_view(rbjson_parse(input, sizeof(input) - 1, &error));
    rbjson_value *list = rbjson_get_key(rbjson_view_value(doc), "list", 4);
    rbjson_value *object = rbjson_get_key(rbjson_view_value(doc), "object", 6);
    rbjson_view *items = rbjson_child_view(doc, list);
    rbjson_view *items_alias = rbjson_child_view(doc, list);
    rbjson_view *members = rbjson_child_view(doc, object);
    rbjson_view *members_alias = rbjson_child_view(doc, object);
    size_t length;
    size_t i;
    assert(items && items_alias && members && members_alias);
    assert(!rbjson_get_index(items, -1) && !rbjson_get_index(items, 4));
    assert(!rbjson_member_at(items, 0) && !rbjson_get_index(members, 0));
    expect_output(rbjson_get_index(items, 3), "4");
    expect_output(rbjson_get_index(items, 1), "2");
    expect_output(rbjson_get_index(items, 2), "3");
    assert(rbjson_remove_index(items_alias, 0) == RBJSON_OK);
    expect_output(rbjson_get_index(items, 2), "4");
    assert(rbjson_insert(items_alias, 1, rbjson_null_view()) == RBJSON_OK);
    expect_output(rbjson_get_index(items, 2), "3");
    assert(rbjson_set_index_value(items_alias, 2, rbjson_null_view()) == RBJSON_OK);
    expect_output(rbjson_get_index(items, 2), "null");

    assert(!strcmp(rbjson_key_at(members, 2, &length), "a") && length == 1);
    expect_output(rbjson_member_at(members, 2), "3");
    assert(!strcmp(rbjson_key_at(members, 1, &length), "b") && length == 1);
    assert(rbjson_remove_key(members_alias, "a", 1) == RBJSON_OK);
    expect_output(rbjson_member_at(members, 1), "4");
    assert(!strcmp(rbjson_key_at(members, 1, &length), "c") && length == 1);

    /* The cached nodes also move when an edit elsewhere in the document
       triggers compaction. */
    for (i = 0; i < 12000; ++i)
        assert(rbjson_set_string(doc, "other", 5, "edit", 4) == RBJSON_OK);
    expect_output(rbjson_get_index(items, 3), "4");
    expect_output(rbjson_member_at(members, 1), "4");
    assert(rbjson_clear(items_alias) == RBJSON_OK);
    assert(!rbjson_get_index(items, 0));
    assert(rbjson_insert(items_alias, 0, rbjson_null_view()) == RBJSON_OK);
    expect_output(rbjson_get_index(items, 0), "null");
    rbjson_release_view(items);
    rbjson_release_view(items_alias);
    rbjson_release_view(members);
    rbjson_release_view(members_alias);
    rbjson_release_view(doc);
}

static void check_large_text_lifetime(void)
{
    const char start[] = "{\"text\":\"\\u00e9\\u0000";
    const char end[] = "\",\"number\":1000e-3}";
    const size_t payload = 100000;
    const size_t total = sizeof(start) - 1 + payload + sizeof(end) - 1;
    char *input = (char *)malloc(total + 1);
    rbjson_error error;
    rbjson_view *doc, *text, *number;
    const char *stored;
    size_t length, i;
    double real;
    assert(input);
    memcpy(input, start, sizeof(start) - 1);
    memset(input + sizeof(start) - 1, 'x', payload);
    memcpy(input + sizeof(start) - 1 + payload, end, sizeof(end));
    doc = owned_view(rbjson_parse(input, total, &error));
    assert(!memcmp(input, start, sizeof(start) - 1));
    free(input);

    text = rbjson_child_view(doc, rbjson_get_key(rbjson_view_value(doc), "text", 4));
    number = rbjson_child_view(doc, rbjson_get_key(rbjson_view_value(doc), "number", 6));
    assert(text && number);
    assert(rbjson_remove_key(doc, "text", 4) == RBJSON_OK);
    for (i = 0; i < 12000; ++i)
        assert(rbjson_set_string(doc, "edit", 4, "reclaim", 7) == RBJSON_OK);
    stored = rbjson_string_bytes(rbjson_view_value(text), &length);
    assert(stored && length == payload + 3 && !memcmp(stored, "\xC3\xA9\0x", 4));
    assert(stored[length - 1] == 'x');
    assert(rbjson_try_double(rbjson_view_value(number), &real) && real == 1.0);
    expect_output(rbjson_view_value(number), "1000e-3");
    rbjson_release_view(text);
    rbjson_release_view(number);
    rbjson_release_view(doc);
}

int main(void)
{
    const char input[] = "{\"n\":9007199254740993,\"a\":[{\"s\":\"a\\u0000b\"}],\"nil\":null}";
    const char replacement[] = "A\0B";
    rbjson_error error;
    rbjson_view *doc = owned_view(rbjson_parse(input, sizeof(input) - 1, &error));
    rbjson_view *other, *array, *item;
    rbjson_value *root, *string;
    char *out;
    char *oversized;
    char deep[2 * (RBJSON_MAX_DEPTH + 1) + 1];
    size_t length;
    size_t i;
    root = rbjson_view_value(doc);
    assert(rbjson_has_key(root, "nil", 3));
    assert(rbjson_is_null(rbjson_get_key(root, "nil", 3)));
    assert(!rbjson_has_key(root, "absent", 6));
    assert(!strcmp(rbjson_kind(rbjson_get_key(root, "n", 1)), "number"));
    assert(rbjson_number_bytes(rbjson_get_key(root, "n", 1), &length));
    assert(length == 16);
    array = rbjson_child_view(doc, rbjson_get_key(root, "a", 1));
    item = rbjson_child_view(array, rbjson_get_index(array, 0));
    assert(item && rbjson_get_index(array, 1) == NULL);
    string = rbjson_get_key(rbjson_view_value(item), "s", 1);
    assert(rbjson_string_bytes(string, &length));
    assert(length == 3 && !memcmp(rbjson_string_bytes(string, 0), "a\0b", 3));
    assert(rbjson_set_string(item, "s", 1, replacement, 3) == RBJSON_OK);
    out = rbjson_write(rbjson_view_value(doc), 0, &length, NULL);
    assert(out && strstr(out, "9007199254740993") && strstr(out, "A\\u0000B"));
    rbjson_free_text(out);
    out = rbjson_write(rbjson_view_value(item), 1, &length, NULL);
    assert(out && strstr(out, "\n") && strstr(out, "A\\u0000B"));
    rbjson_free_text(out);
    other = owned_view(rbjson_parse("true", 4, &error));
    assert(rbjson_set_key_value(item, "ok", 2, other) == RBJSON_OK);
    out = rbjson_write(rbjson_view_value(doc), 0, &length, NULL);
    assert(out && strstr(out, "\"ok\":true"));
    rbjson_free_text(out);
    assert(!rbjson_parse("{\"broken\":]", 11, &error));
    assert(error.message[0] && error.offset < 11);
    assert(!rbjson_is_valid_utf8("\xC0\x80", 2));
    assert(rbjson_set_string(item, "bad", 3, "\xC0\x80", 2) == RBJSON_INVALID_UTF8);
    assert(rbjson_is_valid_utf8("\xCE\xB1\xF0\x9F\x8C\x8D", 6));
    assert(rbjson_set_string(item, "u", 1, "\xCE\xB1", 2) == RBJSON_OK);
    string = rbjson_get_key(rbjson_view_value(item), "u", 1);
    assert(rbjson_string_bytes(string, &length));
    assert(length == 2 && !memcmp(rbjson_string_bytes(string, 0), "\xCE\xB1", 2));
    assert(rbjson_set_string(item, "n\0k", 3, "v", 1) == RBJSON_OK);
    assert(rbjson_has_key(rbjson_view_value(item), "n\0k", 3));
    assert(rbjson_set_index_value(array, 0, other) == RBJSON_OK);
    rbjson_release_view(other);
    out = rbjson_write(rbjson_view_value(doc), 0, &length, NULL);
    assert(out && strstr(out, "\"a\":[true]"));
    rbjson_free_text(out);
    oversized = (char *)malloc(RBJSON_MAX_INPUT_BYTES + 2);
    assert(oversized);
    memset(oversized, ' ', RBJSON_MAX_INPUT_BYTES + 1);
    oversized[0] = '0';
    assert(!rbjson_parse(oversized, RBJSON_MAX_INPUT_BYTES + 1, &error));
    assert(strstr(error.message, "1 MiB"));
    free(oversized);
    for (i = 0; i < RBJSON_MAX_DEPTH + 1; ++i) deep[i] = '[';
    for (i = 0; i < RBJSON_MAX_DEPTH + 1; ++i)
        deep[RBJSON_MAX_DEPTH + 1 + i] = ']';
    assert(!rbjson_parse(deep, 2 * (RBJSON_MAX_DEPTH + 1), &error));
    assert(strstr(error.message, "64 levels"));
    rbjson_release_view(item);
    rbjson_release_view(array);
    rbjson_release_view(doc);
    check_numeric_conversions();
    check_construction_and_edits();
    check_members_and_limits();
    check_compaction_with_views();
    check_storage_and_write_errors();
    check_budget_replacements();
    check_budget_replacement_with_duplicate_key();
    check_indexed_views();
    check_large_text_lifetime();
    puts("PASS: JSON parsing, exact numbers, indexed traversal, live views and limits");
    return 0;
}
