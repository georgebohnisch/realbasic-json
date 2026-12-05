#ifndef REALBASIC_JSON_CORE_H
#define REALBASIC_JSON_CORE_H

#include <stddef.h>
#include "json_build_config.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RBJSON_MAX_INPUT_BYTES (1024U * 1024U)
#define RBJSON_MAX_DEPTH 64U
#define RBJSON_MAX_EDIT_BYTES (128U * 1024U)
#define RBJSON_MAX_OUTPUT_BYTES (2U * 1024U * 1024U)

typedef struct rbjson_doc rbjson_doc;
typedef struct rbjson_view rbjson_view;
typedef struct yyjson_mut_val rbjson_value;
typedef struct rbjson_error {
    size_t offset;
    char message[160];
} rbjson_error;

typedef enum rbjson_type {
    RBJSON_MISSING, RBJSON_NULL, RBJSON_OBJECT, RBJSON_ARRAY,
    RBJSON_STRING, RBJSON_NUMBER, RBJSON_BOOLEAN
} rbjson_type;

typedef enum rbjson_result {
    RBJSON_OK,
    RBJSON_EXPECT_OBJECT,
    RBJSON_EXPECT_ARRAY,
    RBJSON_EXPECT_CONTAINER,
    RBJSON_INVALID_ITEM,
    RBJSON_INVALID_UTF8,
    RBJSON_BAD_INDEX,
    RBJSON_MISSING_KEY,
    RBJSON_DEPTH_LIMIT,
    RBJSON_STORAGE_LIMIT,
    RBJSON_COMPACT_FAILED,
    RBJSON_OUT_OF_MEMORY,
    RBJSON_WRITE_FAILED,
    RBJSON_OUTPUT_LIMIT
} rbjson_result;

rbjson_doc *rbjson_parse(const char *bytes, size_t length, rbjson_error *error);
rbjson_doc *rbjson_new_null(void);
rbjson_doc *rbjson_new_object(void);
rbjson_doc *rbjson_new_array(void);
rbjson_doc *rbjson_new_bool(int value);
rbjson_doc *rbjson_new_string(const char *bytes, size_t length, rbjson_error *error);
rbjson_doc *rbjson_new_number(const char *token, size_t length, rbjson_error *error);
rbjson_doc *rbjson_new_integer(long value, rbjson_error *error);
rbjson_doc *rbjson_new_double(double value, rbjson_error *error);
rbjson_doc *rbjson_clone(rbjson_value *value);
void rbjson_release(rbjson_doc *doc);
rbjson_value *rbjson_root(rbjson_doc *doc);
rbjson_view *rbjson_null_view(void);
rbjson_view *rbjson_root_view(rbjson_doc *doc);
rbjson_view *rbjson_child_view(rbjson_view *parent, rbjson_value *value);
void rbjson_release_view(rbjson_view *view);
/* The view is stable. Borrow its value again after any edit. */
rbjson_value *rbjson_view_value(rbjson_view *view);
rbjson_value *rbjson_get_key(rbjson_value *value, const char *key, size_t length);
rbjson_value *rbjson_get_index(rbjson_value *value, long index);
size_t rbjson_count(rbjson_value *value);
const char *rbjson_key_at(rbjson_value *object, long index, size_t *length);
rbjson_value *rbjson_member_at(rbjson_value *object, long index);
int rbjson_has_key(rbjson_value *value, const char *key, size_t length);
int rbjson_is_null(rbjson_value *value);
int rbjson_is_valid_utf8(const char *bytes, size_t length);
rbjson_type rbjson_get_type(rbjson_value *value);
int rbjson_get_bool(rbjson_value *value);
int rbjson_try_integer(rbjson_value *value, long *result);
int rbjson_try_double(rbjson_value *value, double *result);
const char *rbjson_string_bytes(rbjson_value *value, size_t *length);
const char *rbjson_number_bytes(rbjson_value *value, size_t *length);
const char *rbjson_kind(rbjson_value *value);
const char *rbjson_result_message(rbjson_result result);
rbjson_result rbjson_set_string(rbjson_view *object, const char *key, size_t key_length,
                              const char *text, size_t text_length);
rbjson_result rbjson_set_key_value(rbjson_view *object, const char *key,
                                 size_t key_length, rbjson_view *source);
rbjson_result rbjson_set_index_value(rbjson_view *array, long index, rbjson_view *source);
rbjson_result rbjson_insert(rbjson_view *array, long index, rbjson_view *source);
rbjson_result rbjson_remove_key(rbjson_view *object, const char *key, size_t length);
rbjson_result rbjson_remove_index(rbjson_view *array, long index);
rbjson_result rbjson_clear(rbjson_view *container);
char *rbjson_write(rbjson_value *value, int pretty, size_t *length, rbjson_result *result);
void rbjson_free_text(char *text);

#ifdef __cplusplus
}
#endif
#endif
