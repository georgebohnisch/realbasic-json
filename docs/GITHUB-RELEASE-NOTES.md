# REALBasic JSON v0.1.0

Native JSON parsing, editing, and serialization for REALbasic on Classic
Mac OS. One PowerPC plug-in provides the `JSON` class for roots and nested values.

- Parse with `JSON.Parse(text)` and declare values with `Dim doc As JSON`.
- Check syntax and UTF-8 with `IsValid`, `ErrorMessage`, and
  `ErrorOffset`. The validator example shows both outcomes on Mac OS 9.
- Create and inspect every JSON value type. Walk objects and arrays and
  add, replace, insert, or remove entries.
- Chain lookups through missing keys and indexes. Use `IsMissing` for absent
  values and `IsNull` for explicit JSON null.
- Reclaim unused edit storage while preserving existing nested views.
  Read failures through `LastErrorMessage` and receive UTF-8-tagged strings.
- Reuse space from replaced object members and array elements at the edit
  limit. Retained views continue to own their original values.
- Preserve exact number tokens through parsing, editing, and serialization.
  Write compact JSON or use `ToString(True)` for indented output.
- Traverse arrays and object members in order with linear work. Convert exact
  whole numbers to Integers while retaining their original JSON spelling.
- Reduce peak allocations when parsing large documents by sizing their
  mutable pools and reusing dense decoded input.

## Install

Extract `REALBasic-JSON-v0.1.0.zip` and transfer `REALBasic-JSON.bin` to
Classic Mac OS. Decode it with StuffIt Expander 6.0, then install the
resulting `REALBasic JSON` in the REALbasic `Plugins` folder with the IDE closed.

Verified with REALbasic 5.5.5 Classic on Mac OS 9.2.1 PowerPC under QEMU.
The MacBinary was installed and exercised in IDE Run and three saved Classic
PowerPC test apps.

See the [API](API.md) and [checksums](RELEASES.md). The separate source ZIP
includes the MIT project license and vendored yyjson.

## Candidate status

The local binary candidate uses project-owned runtime code and Classic Mac OS
system imports. See the [distribution terms](RELEASING.md#distribution-terms)
for the compiled REALbasic SDK glue.
