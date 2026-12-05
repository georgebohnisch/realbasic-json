/* Classic PowerPC REALbasic 5.5.5 adapter. The SDK and glue stay private. */
#include "rb_plugin.h"
#include "json_core.h"
#include <string.h>

namespace {
struct State {
    rbjson_view *view;
    long errorOffset;
    char errorMessage[160];
    rbjson_result lastResult;
    Boolean missing;
};

extern REALclassDefinition jsonClass;

static State *state(REALobject self)
{
    return self ? static_cast<State *>(REALGetClassData(self, &jsonClass)) : NULL;
}

static rbjson_view *viewOf(REALobject self)
{
    State *s = state(self);
    return s ? s->view : NULL;
}

static rbjson_value *valueOf(REALobject self)
{
    return rbjson_view_value(viewOf(self));
}

static const char *bytes(REALstring value)
{
    return value ? REALCString(value) : "";
}

static size_t size(REALstring value)
{
    return value ? (size_t)value->Length() : 0;
}

static REALstring resultString(const char *text, size_t length)
{
    const unsigned long utf8Encoding = 0x08000100UL; /* kCFStringEncodingUTF8 */
    REALstring result = REALBuildString(text ? text : "", (int)length);
    if (result) REALSetStringEncoding(result, utf8Encoding);
    return result;
}

static void initialize(REALobject self)
{
    State *s = state(self);
    if (!s || s->view) return;
    s->view = rbjson_null_view();
    s->errorOffset = 0;
    s->errorMessage[0] = 0;
    s->lastResult = RBJSON_OK;
    s->missing = 0;
}

static void destroy(REALobject self, void *)
{
    State *s = state(self);
    if (!s) return;
    rbjson_release_view(s->view);
    s->view = NULL;
}

static REALobject wrap(rbjson_view *view, const rbjson_error *error, Boolean missing = 0)
{
    REALobject object;
    State *s;
    if (!view && !error && !missing) return NULL;
    object = REALnewInstance("JSON");
    s = state(object);
    if (!s) {
        rbjson_release_view(view);
        if (object) REALUnlockObject(object);
        return NULL;
    }
    rbjson_release_view(s->view);
    s->view = view;
    s->errorOffset = error ? (long)error->offset : 0;
    s->lastResult = RBJSON_OK;
    s->missing = missing;
    if (error) {
        const char *message = (view || error->message[0])
            ? error->message : rbjson_result_message(RBJSON_OUT_OF_MEMORY);
        strncpy(s->errorMessage, message, sizeof(s->errorMessage) - 1);
        s->errorMessage[sizeof(s->errorMessage) - 1] = 0;
    } else {
        s->errorMessage[0] = 0;
    }
    return object;
}

static REALobject takeDocument(rbjson_doc *doc, const rbjson_error *error)
{
    rbjson_view *view = rbjson_root_view(doc);
    rbjson_release(doc);
    return wrap(view, error);
}

static REALobject parse(REALstring text)
{
    rbjson_error error;
    rbjson_doc *doc = rbjson_parse(bytes(text), size(text), &error);
    return takeDocument(doc, &error);
}

static REALobject parseFromInstance(REALobject, REALstring text)
{
    return parse(text);
}

static REALobject makeParser(void)
{
    return REALnewInstance("JSON");
}

static REALobject newObject(REALobject)
{
    return takeDocument(rbjson_new_object(), NULL);
}

static REALobject newArray(REALobject)
{
    return takeDocument(rbjson_new_array(), NULL);
}

static REALobject newNull(REALobject)
{
    return wrap(rbjson_null_view(), NULL);
}

static REALobject fromString(REALobject, REALstring text)
{
    rbjson_error error;
    rbjson_doc *doc = rbjson_new_string(bytes(text), size(text), &error);
    return takeDocument(doc, &error);
}

static REALobject fromBoolean(REALobject, Boolean value)
{
    return takeDocument(rbjson_new_bool(value), NULL);
}

static REALobject fromNumber(REALobject, REALstring token)
{
    rbjson_error error;
    rbjson_doc *doc = rbjson_new_number(bytes(token), size(token), &error);
    return takeDocument(doc, &error);
}

static REALobject fromInteger(REALobject, long value)
{
    rbjson_error error;
    rbjson_doc *doc = rbjson_new_integer(value, &error);
    return takeDocument(doc, &error);
}

static REALobject fromDouble(REALobject, double value)
{
    rbjson_error error;
    rbjson_doc *doc = rbjson_new_double(value, &error);
    return takeDocument(doc, &error);
}

static REALobject wrapLookup(rbjson_view *parent, rbjson_value *value)
{
    if (!value) return wrap(NULL, NULL, 1);
    return wrap(rbjson_child_view(parent, value), NULL);
}

static REALobject valueKey(REALobject self, REALstring key)
{
    rbjson_view *parent = viewOf(self);
    rbjson_value *value = rbjson_get_key(rbjson_view_value(parent), bytes(key), size(key));
    return wrapLookup(parent, value);
}

static REALobject valueIndex(REALobject self, long index)
{
    rbjson_view *parent = viewOf(self);
    return wrapLookup(parent, rbjson_get_index(parent, index));
}

static REALobject memberAt(REALobject self, long index)
{
    rbjson_view *parent = viewOf(self);
    return wrapLookup(parent, rbjson_member_at(parent, index));
}

static REALstring keyAt(REALobject self, long index)
{
    size_t length = 0;
    const char *key = rbjson_key_at(viewOf(self), index, &length);
    return resultString(key, length);
}

static long count(REALobject self, long)
{
    return (long)rbjson_count(valueOf(self));
}

static Boolean reportEdit(REALobject self, rbjson_result result)
{
    State *s = state(self);
    if (s) s->lastResult = result;
    return result == RBJSON_OK;
}

static Boolean setKeyValue(REALobject self, REALstring key, REALobject replacement)
{
    return reportEdit(self, rbjson_set_key_value(viewOf(self), bytes(key), size(key),
                                                viewOf(replacement)));
}

static Boolean setIndexValue(REALobject self, long index, REALobject replacement)
{
    return reportEdit(self, rbjson_set_index_value(viewOf(self), index, viewOf(replacement)));
}

static void assignKey(REALobject self, REALstring key, REALobject replacement)
{
    setKeyValue(self, key, replacement);
}

static void assignIndex(REALobject self, long index, REALobject replacement)
{
    setIndexValue(self, index, replacement);
}

static Boolean setString(REALobject self, REALstring key, REALstring text)
{
    return reportEdit(self, rbjson_set_string(viewOf(self), bytes(key), size(key),
                                             bytes(text), size(text)));
}

static Boolean hasKey(REALobject self, REALstring key)
{
    return rbjson_has_key(valueOf(self), bytes(key), size(key));
}

static Boolean insert(REALobject self, long index, REALobject item)
{
    return reportEdit(self, rbjson_insert(viewOf(self), index, viewOf(item)));
}

static Boolean append(REALobject self, REALobject item)
{
    return insert(self, (long)rbjson_count(valueOf(self)), item);
}

static Boolean removeKey(REALobject self, REALstring key)
{
    return reportEdit(self, rbjson_remove_key(viewOf(self), bytes(key), size(key)));
}

static Boolean removeIndex(REALobject self, long index)
{
    return reportEdit(self, rbjson_remove_index(viewOf(self), index));
}

static Boolean clear(REALobject self)
{
    return reportEdit(self, rbjson_clear(viewOf(self)));
}

static REALobject clone(REALobject self)
{
    State *s = state(self);
    if (s && s->missing) return wrap(NULL, NULL, 1);
    return takeDocument(rbjson_clone(rbjson_view_value(s ? s->view : NULL)), NULL);
}

static Boolean isMissing(REALobject self, long)
{
    State *s = state(self);
    return s && s->missing;
}

static Boolean isNull(REALobject self, long)
{
    return rbjson_is_null(valueOf(self));
}

static Boolean isValid(REALobject self, long)
{
    return valueOf(self) != NULL;
}

static Boolean isObject(REALobject self, long)
{
    return rbjson_get_type(valueOf(self)) == RBJSON_OBJECT;
}

static Boolean isArray(REALobject self, long)
{
    return rbjson_get_type(valueOf(self)) == RBJSON_ARRAY;
}

static Boolean isString(REALobject self, long)
{
    return rbjson_get_type(valueOf(self)) == RBJSON_STRING;
}

static Boolean isNumber(REALobject self, long)
{
    return rbjson_get_type(valueOf(self)) == RBJSON_NUMBER;
}

static Boolean isBoolean(REALobject self, long)
{
    return rbjson_get_type(valueOf(self)) == RBJSON_BOOLEAN;
}

static REALstring stringValue(REALobject self, long)
{
    size_t length = 0;
    const char *text = rbjson_string_bytes(valueOf(self), &length);
    return resultString(text, length);
}

static REALstring numberToken(REALobject self, long)
{
    size_t length = 0;
    const char *text = rbjson_number_bytes(valueOf(self), &length);
    return resultString(text, length);
}

static Boolean booleanValue(REALobject self, long)
{
    return rbjson_get_bool(valueOf(self));
}

static Boolean tryInteger(REALobject self, long *result)
{
    return rbjson_try_integer(valueOf(self), result);
}

static Boolean tryDouble(REALobject self, double *result)
{
    return rbjson_try_double(valueOf(self), result);
}

static long integerValue(REALobject self, long)
{
    long result = 0;
    tryInteger(self, &result);
    return result;
}

static double doubleValue(REALobject self, long)
{
    double result = 0.0;
    tryDouble(self, &result);
    return result;
}

static REALstring kind(REALobject self, long)
{
    State *s = state(self);
    const char *name = s && (s->view || s->missing)
        ? rbjson_kind(rbjson_view_value(s->view)) : "invalid";
    return resultString(name, strlen(name));
}

static REALstring errorMessage(REALobject self, long)
{
    State *s = state(self);
    return resultString(s ? s->errorMessage : "", s ? strlen(s->errorMessage) : 0);
}

static long errorOffset(REALobject self, long)
{
    State *s = state(self);
    return s ? s->errorOffset : 0;
}

static REALstring lastErrorMessage(REALobject self, long)
{
    State *s = state(self);
    const char *message = rbjson_result_message(s ? s->lastResult : RBJSON_OK);
    return resultString(message, strlen(message));
}

static REALstring write(REALobject self, int pretty)
{
    size_t length = 0;
    rbjson_result status;
    char *text = rbjson_write(valueOf(self), pretty, &length, &status);
    REALstring result = resultString(text, length);
    rbjson_free_text(text);
    reportEdit(self, status == RBJSON_OK && !result ? RBJSON_OUT_OF_MEMORY : status);
    return result;
}

static REALstring writeCompact(REALobject self)
{
    return write(self, 0);
}

static REALstring writePretty(REALobject self, Boolean pretty)
{
    return write(self, pretty != 0);
}

#define JSON_PROPERTY(name, type, getter) \
    {0, name, type, 0, (REALproc)getter, REALnoImplementation, 0, REALnoImplementation, 0, 0}

static REALproperty properties[] = {
    JSON_PROPERTY("IsValid", "Boolean", isValid),
    JSON_PROPERTY("IsMissing", "Boolean", isMissing),
    JSON_PROPERTY("Kind", "String", kind),
    JSON_PROPERTY("IsNull", "Boolean", isNull),
    JSON_PROPERTY("IsObject", "Boolean", isObject),
    JSON_PROPERTY("IsArray", "Boolean", isArray),
    JSON_PROPERTY("IsString", "Boolean", isString),
    JSON_PROPERTY("IsNumber", "Boolean", isNumber),
    JSON_PROPERTY("IsBoolean", "Boolean", isBoolean),
    JSON_PROPERTY("Count", "Integer", count),
    JSON_PROPERTY("StringValue", "String", stringValue),
    JSON_PROPERTY("NumberToken", "String", numberToken),
    JSON_PROPERTY("BooleanValue", "Boolean", booleanValue),
    JSON_PROPERTY("IntegerValue", "Integer", integerValue),
    JSON_PROPERTY("DoubleValue", "Double", doubleValue),
    JSON_PROPERTY("ErrorMessage", "String", errorMessage),
    JSON_PROPERTY("LastErrorMessage", "String", lastErrorMessage),
    JSON_PROPERTY("ErrorOffset", "Integer", errorOffset)
};

#undef JSON_PROPERTY

static REALmethodDefinition methods[] = {
    {(REALproc)initialize, REALnoImplementation, "JSON()"},
    {(REALproc)parseFromInstance, REALnoImplementation, "Parse(Text As String) As JSON"},
    {(REALproc)newObject, REALnoImplementation, "NewObject() As JSON"},
    {(REALproc)newArray, REALnoImplementation, "NewArray() As JSON"},
    {(REALproc)newNull, REALnoImplementation, "NewNull() As JSON"},
    {(REALproc)fromString, REALnoImplementation, "FromString(Text As String) As JSON"},
    {(REALproc)fromBoolean, REALnoImplementation, "FromBoolean(Value As Boolean) As JSON"},
    {(REALproc)fromNumber, REALnoImplementation, "FromNumber(Token As String) As JSON"},
    {(REALproc)fromInteger, REALnoImplementation, "FromInteger(Value As Integer) As JSON"},
    {(REALproc)fromDouble, REALnoImplementation, "FromDouble(Value As Double) As JSON"},
    {(REALproc)valueKey, (REALproc)assignKey, "Value(Key As String) As JSON"},
    {(REALproc)valueIndex, (REALproc)assignIndex, "Value(Index As Integer) As JSON"},
    {(REALproc)keyAt, REALnoImplementation, "KeyAt(Index As Integer) As String"},
    {(REALproc)memberAt, REALnoImplementation, "MemberAt(Index As Integer) As JSON"},
    {(REALproc)hasKey, REALnoImplementation, "HasKey(Key As String) As Boolean"},
    {(REALproc)tryInteger, REALnoImplementation, "TryInteger(ByRef Result As Integer) As Boolean"},
    {(REALproc)tryDouble, REALnoImplementation, "TryDouble(ByRef Result As Double) As Boolean"},
    {(REALproc)setKeyValue, REALnoImplementation,
     "SetValue(Key As String, Item As JSON) As Boolean"},
    {(REALproc)setIndexValue, REALnoImplementation,
     "SetValue(Index As Integer, Item As JSON) As Boolean"},
    {(REALproc)setString, REALnoImplementation,
     "SetString(Key As String, Text As String) As Boolean"},
    {(REALproc)append, REALnoImplementation, "Append(Item As JSON) As Boolean"},
    {(REALproc)insert, REALnoImplementation, "Insert(Index As Integer, Item As JSON) As Boolean"},
    {(REALproc)removeKey, REALnoImplementation, "Remove(Key As String) As Boolean"},
    {(REALproc)removeIndex, REALnoImplementation, "Remove(Index As Integer) As Boolean"},
    {(REALproc)clear, REALnoImplementation, "Clear() As Boolean"},
    {(REALproc)clone, REALnoImplementation, "Clone() As JSON"},
    {(REALproc)writeCompact, REALnoImplementation, "ToString() As String"},
    {(REALproc)writePretty, REALnoImplementation, "ToString(Pretty As Boolean) As String"}
};

REALclassDefinition jsonClass = {
    kCurrentREALControlVersion, "JSON", 0, sizeof(State), 0,
    (REALproc)initialize, (REALproc)destroy,
    properties, sizeof(properties) / sizeof(properties[0]),
    methods, sizeof(methods) / sizeof(methods[0]),
    0, 0, 0, 0, 0, 0, 0, 0, 0
};

/* REALbasic 5.5.5 evaluates the bare JSON in JSON.Parse as a call to JSON(). */
static REALmethodDefinition jsonFactory = {
    (REALproc)makeParser, REALnoImplementation, "JSON() As JSON"
};

static REALmethodDefinition parseGlobal = {
    (REALproc)parse, REALnoImplementation, "JSONParse(Text As String) As JSON"
};
} /* namespace */

extern "C" void PluginEntry(void)
{
    REALRegisterClass(&jsonClass);
    REALRegisterMethod(&jsonFactory);
    REALRegisterMethod(&parseGlobal);
}
