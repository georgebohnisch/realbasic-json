# JSON API

The same `JSON` class represents roots and nested values. `JSON.Parse` and
the other factories can be called with `JSON.` directly in REALbasic 5.5.5.
`JSONParse(text)` is also available.

## Parse and create

| Call | Result |
| --- | --- |
| `JSON.Parse(Text As String) As JSON` | Parse an object, array, or scalar. |
| `JSON.NewObject() As JSON` | An empty object. |
| `JSON.NewArray() As JSON` | An empty array. |
| `JSON.NewNull() As JSON` or `New JSON` | A valid JSON null. |
| `JSON.FromString(Text As String) As JSON` | A string from UTF-8 bytes. |
| `JSON.FromBoolean(Value As Boolean) As JSON` | JSON true or false. |
| `JSON.FromInteger(Value As Integer) As JSON` | A Classic REALbasic Integer as a number. |
| `JSON.FromDouble(Value As Double) As JSON` | A finite Double as a number. |
| `JSON.FromNumber(Token As String) As JSON` | One exact JSON number token without surrounding whitespace. |

A parse or scalar conversion error yields a `JSON` value with `IsValid`
false and `Kind` equal to `invalid`. Read `ErrorMessage` and `ErrorOffset`.
The offset is a zero-based byte position for parse errors.

## Inspect and read

| Member | Meaning |
| --- | --- |
| `IsValid`, `IsMissing`, `IsNull`, `IsObject`, `IsArray`, `IsString`, `IsNumber`, `IsBoolean` | Check the value type or validity. |
| `Kind As String` | `object`, `array`, `string`, `number`, `true`, `false`, `null`, `missing`, or `invalid`. |
| `Value(Key As String) As JSON`, `HasKey(Key As String) As Boolean` | Read or test an object member. |
| `Value(Index As Integer) As JSON` | Read an array element at a zero-based index. |
| `Count As Integer` | Number of members or elements. Scalars and missing values return zero. |
| `KeyAt(Index As Integer) As String`, `MemberAt(Index As Integer) As JSON` | Enumerate object members in stored order. |
| `StringValue As String`, `BooleanValue As Boolean` | Read a string or Boolean. Other types yield an empty string or false. |
| `NumberToken As String` | Read the exact original spelling of a number. |
| `IntegerValue As Integer`, `DoubleValue As Double` | Read a number as a native value. Failed conversions yield zero. |
| `TryInteger(ByRef Result As Integer) As Boolean`, `TryDouble(ByRef Result As Double) As Boolean` | Convert with a success check. The result variable changes on success. |

`Value(key)`, `Value(index)`, and `MemberAt(index)` return a `JSON` with
`IsMissing` true if there is no matching value. This includes out-of-range
indexes and lookups on scalars. Further lookups on a missing value return
missing. `IsValid` is false for missing values.

Explicit JSON null has `IsNull` and `IsValid` true. `HasKey` is true for a
present object member whose value is null. Use `IsMissing` in place of a
`Nil` check on a lookup result.

See [the chained lookup example](GETTING-STARTED.md#read-optional-values)
for handling a value, explicit null, a missing key, and a missing index.

`TryInteger` accepts exact whole numbers in the signed 32-bit range,
including decimal and exponent spellings such as `5.0` and `1000e-3`.
It preserves the original `NumberToken` and rejects fractional values.
`TryDouble` can round values and reports failure for a number outside the
finite Double range.

Parsed objects can contain duplicate keys. `Value(key)` reads the first
match. `KeyAt` and `MemberAt` allow enumeration of every member. Use `Count`
to bound the indexes, since the empty string is a valid object key.
Sequential indexed reads on the same view advance through the container.

## Edit and serialize

| Member | Effect |
| --- | --- |
| `Value(key) = item`, `Value(index) = item` | Assign a `JSON` value to an object member or replace an existing array element. |
| `SetValue(key, item)`, `SetValue(index, item)` | Perform the assignment and return a Boolean success result. |
| `SetString(key, text)` | Set an object member from UTF-8 text and report success. |
| `Append(item)`, `Insert(index, item)` | Add to an array and report success. An insertion at `Count` appends. |
| `Remove(key)`, `Remove(index)` | Remove from an object or array and report whether an entry was removed. |
| `Clear()` | Empty an object or array and report success. |
| `Clone() As JSON` | Make an independent copy of a value and its children. |
| `ToString() As String`, `ToString(Pretty As Boolean) As String` | Write compact UTF-8 JSON or indent with LF line endings. |
| `LastErrorMessage As String` | Read the latest edit or serialization error on this instance. A successful operation clears it. |

Lookups of present values return live views. Editing a returned container
updates the original document. Assignment and insertion copy the supplied
value. Setting a key replaces matching members with one member, and removing
a key removes every match.
If you remove a value while holding a view into it, that view and any held
views into its children stay usable together.

`Clone` preserves a missing result. Assigning, inserting, or serializing a
missing value fails and reports through `LastErrorMessage`.

Read `LastErrorMessage` immediately after a rejected edit or failed
`ToString` call. In particular, indexed assignment reports through this
property. Parse diagnostics are available through `ErrorMessage` and
`ErrorOffset`.

For a Classic Mac OS dialog, use the line-break conversion in the
[first document example](../examples/FirstDocument.rb.txt).

```realbasic
Dim doc As JSON
Dim items As JSON
doc = JSON.NewObject
items = JSON.NewArray
If items.Append(JSON.FromNumber("9007199254740993")) Then
  doc.Value("items") = items
  doc.Value("ready") = JSON.FromBoolean(True)
End If
MsgBox doc.ToString(True)
```

## Limits

Pass UTF-8 bytes for parse input, keys, and strings. Use
`ConvertEncoding(text, Encodings.UTF8)` for text read from a MacRoman
control. Returned strings carry the UTF-8 encoding in REALbasic.

Parse input is limited to 1 MiB and 64 container levels. On Classic Mac OS,
the application's memory partition must also fit the parsed document and
temporary allocations. The document allows 128 KiB of storage growth above
its initial tree. Edits reclaim unused storage automatically. When a
replacement needs more space, the limit applies to the resulting document
and any detached values still held by views. Release unused views or remove
values to recover space. `Clone` starts with its own storage budget.
Rejected edits preserve document contents. `ToString` returns an empty
string if writing fails or exceeds 2 MiB, and sets `LastErrorMessage`.
