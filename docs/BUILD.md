# Build and verification

The matching REALbasic 5.5.5 Plugins SDK, CodeWarrior Pro 8.3, Apple libraries,
and Mac OS 9 guest are local licensed tools. They are not part of this source
tree or a redistributable package. The TLS repository was used only as a
read-only reference for target settings, library order, HFS transport, and
QEMU operation.

## Host core check

Run from the repository root:

```sh
clang -std=c89 -pedantic-errors -Wall -Wextra -Werror \
  -Wno-deprecated-declarations -fsanitize=address,undefined \
  -I src -I third_party/yyjson -include src/json_build_config.h \
  src/json_core.c third_party/yyjson/yyjson.c tests/host_core.c \
  -o /private/tmp/rbjson-host-core
/private/tmp/rbjson-host-core
```

The host test covers construction, exact numeric tokens and checked
conversions, nested lookup, member order, duplicate keys, object and array
edits, clone independence, embedded NUL, UTF-8 validation, compact and pretty
serialization, parse errors, edit-storage reclamation, indexed traversal,
and the input, output, and depth bounds. Keep assertions enabled when
compiling the test program.

## Private Classic PPC build

Provide your own SDK and a Classic PPC CodeWarrior target exported as XML.
Keep the staged output private and outside this source tree:

```sh
python3 tools/stage_classic.py \
  --sdk /path/to/REALbasic-5.5.5-Plugins-SDK \
  --template /path/to/Classic-PPC-target.xml \
  --lock release/BUILD-LOCK.json \
  --out /private/tmp/rbjson-classic-private
```

The staged folder contains a build manifest, this plug-in's sources, a copy of
yyjson's MIT notice, and private SDK glue and headers. Preserve the generated
`RBJSONClassic.xml` CR line endings. Set staged source/header/XML Finder types
to `TEXT` as needed and carry the folder into the guest in an HFS image. Copy
it to a writable guest folder before importing the CodeWarrior project.
The [build lock](../release/BUILD-LOCK.json) checks the staged files and
ordered link entries. For an experiment with different local inputs,
omit `--lock` and use the new manifest to track the differences.

Import `RBJSONClassic.xml`, save the `.mcp` beside it, and build the Classic
PowerPC target. Its link inputs are `PluginMain.cpp`, `JSONPlugin.cpp`,
`json_core.c`, `ClassicRuntime.c`, `ClassicCFM.c`, `yyjson.c`,
`InterfaceLib`, `ThreadsLib`, `MathLib`, and `CarbonLib`, in that order.
Retain the link map privately for comparison against the build lock.
The runtime boundary uses the Classic Memory Manager. The CFM bridge
provides indirect calls and PowerPC support for yyjson's decimal conversion.

The resulting `REALBasic JSON` has Finder type `RBPl`, creator `RBv2`, and
a `PLPC` 128 PowerPC resource. Transfer and archive it in a format that
preserves both Mac file forks. The SDK, Apple libraries, toolchain and guest
are private inputs.

Quit REALbasic, copy the built `REALBasic JSON` plug-in to the installed
`Plugins` folder, and relaunch REALbasic. The disposable snippets in `tests/`
go inside a PushButton `Action` in a new desktop project. To generate a
project from `JSONSmoke.rb.txt`, pass a local REALbasic 5.5.5 XML donor to
`tools/prepare_realbasic_smoke.py`. Set the generated project's Finder type to
`TEXT` and creator to `RBv2` before transferring it in an HFS image.

## Run the full API tests

Generate the expanded smoke project by adding
`--source tests/JSONFullSmoke.rb.txt --name "RBJSON Full PPC"` to the XML
generator command. In REALbasic's Build Settings select Mac OS 8–9
(Classic), then choose File > Build Application.

For `JSONTraversal.rb.txt` and `JSONReliability.rb.txt`, give the saved apps
8192 K of preferred memory in Finder's Get Info window under Memory. The
traversal test retains a 128 KiB string across compaction. The reliability
test replaces 64 KiB strings at the edit limit and checks retained views.

For the versioned download, use [Classic packaging](DOWNLOAD-PACKAGING.md).
See the [release record](RELEASES.md) for the MacBinary ZIP and the
[installation results](STATUS.md) for the tested configuration.

## Earlier Classic run

On the existing Mac OS 9.2.1 PPC guest, the CodeWarrior target linked with
zero errors and 1,733 warnings, predominantly overlapping Apple import
warnings. The built plug-in was 100 KiB in Finder, and REALbasic loaded it
after a restart. REALbasic IDE Run compiled the following button tests and the
Classic debug app produced these results:

| Source | Result |
| --- | --- |
| `JSONFallbackBody.rb.txt` | `JSONParse` and compact `ToString` returned `{"a":1}`. |
| `JSONEditShort.rb.txt` | `SetString` changed the member to `Grace`; compact and pretty `ToString` returned strings. |
| `JSONNestedShort.rb.txt` | Zero-based `Value` chaining returned `9007199254740993` from `NumberToken`. |
| `JSONIndexedSetter.rb.txt` | `doc.Value("s") = replacement` compiled and `StringValue` returned `Grace`. |
| `JSONNullPretty.rb.txt` | `HasKey`, `IsNull`, and pretty LF check displayed `PASS null and pretty`. |
| `JSONParseError.rb.txt` | Malformed `{` displayed `unexpected end of data at 1`. |

## Parser spellings

A temporary plug-in registered the `JSON` class and two modules with the
same `Parse` implementation. The IDE compiled `JSONParser.Parse(text)` and
the running app read the expected value from the returned `JSON` object.
`JSON.Parse(text)` reported “This method or property does not exist” on the
same build. Registering the `JSON` module before the class produced the
same error.

The working adapter registers a global `JSON()` factory and an instance
`Parse` method on `JSON`. REALbasic evaluates the bare `JSON` in
`JSON.Parse(text)` by calling the factory, then calls `Parse` on the returned
instance. The instrumented test observed one factory call. In
`Dim doc As JSON`, the name still refers to the class.

The factory build linked with zero errors and 1,733 warnings. The generated
`JSONSmoke.rb.txt` project passed through REALbasic 5.5.5 IDE Run on
Mac OS 9.2.1. It verified `JSON.Parse(text)`, `JSONParse(text)`, and
`New JSON`, plus nested lookup, exact number tokens, editing, and both output
formats.
