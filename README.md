# REALBasic JSON

Parse, build, edit, and write JSON from REALbasic on Classic Mac OS. One native
PowerPC plug-in provides a single `JSON` class for documents and nested values.

> **Compatibility.** Tested with REALbasic 5.5.5 Classic on Mac OS 9.2.1
> (PowerPC under QEMU). See [verification](docs/STATUS.md) for the exact
> build and test coverage.

![REALbasic on Mac OS 9 displaying Apple Computer's Infinite Loop address and a products array](docs/images/json-example.png)

*The first document example parses the address, appends iBook to the products
array, and writes indented JSON.*

## Choose an operation

| Use | When you need |
| --- | --- |
| `JSON.Parse(text)`, `IsValid`, `ErrorOffset` | Parse and validate a JSON document or scalar and find a syntax error. |
| `Value(key)`, `Value(index)`, `Count` | Read nested objects and arrays or enumerate their members. |
| `IsMissing`, `IsNull` | Distinguish absent values from explicit JSON null in a chained lookup. |
| `JSON.NewObject`, `JSON.NewArray`, scalar factories | Build a document from REALbasic values. |
| `SetValue`, `Append`, `Insert`, `Remove` | Update members and array elements. |
| `ToString`, `ToString(True)` | Write compact or indented JSON. |

## JSON compatibility

Objects, arrays, strings, numbers, Booleans, and null can all appear at any
level. Array indexes start at zero. A missing key or index returns a `JSON`
value with `IsMissing` true, so further `Value` calls are safe. Explicit JSON
null has `IsNull` true. Replace checks like `doc.Value("name") Is Nil` with
`doc.Value("name").IsMissing`.

- **Text.** Parse input, keys, and strings use UTF-8 bytes. Embedded NUL
  characters are preserved in values and keys. Returned strings carry the
  UTF-8 encoding in REALbasic.
- **Numbers.** `NumberToken` and serialization preserve the original number
  text, including large integers. `TryInteger` accepts exact whole numbers
  in the Classic REALbasic Integer range. `TryDouble` has the usual
  floating-point rounding.
- **Limits.** Parse input is capped at 1 MiB and 64 container levels. The
  plug-in reclaims unused edit storage as needed and caps the size of
  serialized output. Read `LastErrorMessage` if an edit or write fails.
  See the [API reference](docs/API.md#limits).

## Start here

- [Install the plug-in and parse your first document](docs/GETTING-STARTED.md)
- [Read optional fields with chained lookups](docs/GETTING-STARTED.md#read-optional-values)
- [Try the interactive JSON validator on Mac OS 9](docs/GETTING-STARTED.md#validate-json)
- [API reference and editing examples](docs/API.md)
- [Release files and test results](docs/RELEASES.md)

## For maintainers

- [Build from source](docs/BUILD.md) and [inspect the source layout](src/README.md)
- [Verified behavior](docs/STATUS.md) and [Classic test matrix](docs/RELEASE-TEST-MATRIX.md)
- [Release checklist](docs/RELEASING.md) and [MacBinary packaging](docs/DOWNLOAD-PACKAGING.md)

## License

Original project code, tools, documentation, and examples are licensed under
the [MIT License](LICENSE). The bundled yyjson source retains its own
[MIT notice](third_party/yyjson/LICENSE). The [dependency notes](docs/DEPENDENCIES.md)
identify the private SDK and build inputs.

REALBasic JSON is an independent project.
