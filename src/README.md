# Source layout

| File | Role |
| --- | --- |
| `JSONPlugin.cpp` | REALbasic classes, properties, method signatures, and string exchange. |
| `json_core.c`, `json_core.h` | C89 JSON value operations, lifetime, and limits. |
| `ClassicRuntime.c` | C memory functions backed by the Classic Memory Manager. |
| `ClassicCFM.c` | PowerPC indirect calls and compiler support for decimal conversion. |
| `json_build_config.h`, `MixedPrefix.h` | Classic PowerPC compiler configuration. |
| [`third_party/yyjson/`](../third_party/yyjson/) | Pinned parser and writer. |

The REALbasic adapter owns stable views into the native document. During
compaction the core copies the live tree and any removed subtrees held by
views, then updates their native pointers before releasing the old storage.
A document revision invalidates indexed cursors after edits and compaction.
For large parses, the core sizes the mutable pools from the parsed document.
Dense decoded input can back raw number tokens and strings until the next
compaction copies those bytes into the mutable pool.

The adapter registers `JSON()` as a global factory. In a call like
`JSON.Parse(text)`, REALbasic evaluates the factory and calls the instance
method on its result. In `Dim doc As JSON` the identifier names the class.
The build uses the local SDK's Classic glue to register the adapter.
