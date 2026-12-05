# Verified behavior

## v0.1.0 release candidate

Tested with StuffIt Expander 6.0 and REALbasic 5.5.5 Classic on Mac OS
9.2.1 PowerPC under QEMU.

| Area | Result |
| --- | --- |
| Download | The MacBinary extracted from the ZIP decoded with StuffIt Expander 6.0. The decoded `REALBasic JSON` loaded from the IDE's Plugins folder. |
| CodeWarrior 8.3 build | Zero errors and 1,733 duplicate Apple import warnings. The link map identified project-owned runtime routines, and the PowerPC loader listed `InterfaceLib` as its sole import library. |
| Full API in the IDE | The expanded smoke project passed creation, numeric conversions, enumeration, array and object editing, cloning, a large array round trip, and syntax and UTF-8 rejection. |
| Missing lookups | The full API project passed chained lookups through absent keys and out-of-range indexes. It distinguished missing values from explicit JSON null and parse errors, preserved missing status on clone, and reported rejected edits and serialization. |
| Sustained edits | The reliability project passed 12,000 edits through a detached nested view. It also verified that related views stayed live, releasing a view restored capacity, rejected operations reported an error, and returned text carried the UTF-8 encoding. |
| Replacements at the limit | The reliability project replaced 64 KiB object members and array elements after reclaiming the prior values. Holding a view kept the old value live, and the resulting storage-limit error preserved the original contents. |
| Indexed traversal in the IDE | The traversal project walked 4,097 array entries and 4,097 object members, then verified reads after alias edits and compaction, exact Integer conversion, retained parsed text, and MacRoman input converted to UTF-8. |
| Standalone | The full smoke, reliability, and traversal projects passed as saved Classic PowerPC apps launched from Finder with REALbasic closed. The reliability and traversal stress tests used 8 MiB preferred memory partitions. |
| Compatibility | The older smoke project passed `JSON.Parse`, `JSONParse`, `New JSON`, exact numbers, lookup, and output. |
| Examples | The Infinite Loop example appended iBook and displayed the indented result. The [validator](GETTING-STARTED.md#validate-json) accepted that document and reported an error at byte 219 after the closing brace was removed. |
| Host | Strict C89 and sanitizer checks passed. All 20,000 exact decimal conversions and 10,004 Integer and Double constructor round trips matched. The parser produced permitted outcomes for all 318 cases in the pinned [JSONTestSuite corpus](https://github.com/nst/JSONTestSuite/tree/1ef36fa01286573e846ac449e8683f8833c5b26a/test_parsing). |

Host fault injection forced each allocation to fail in turn in the tested
replacement paths, six for an object and four for an array. Each failure
preserved the original contents and views, and each retry succeeded.

The host benchmark showed roughly linear scaling for sequential walks. For
inputs near 1 MiB, tracked peak allocations fell from 10.93 to 9.88 MB for a
dense numeric array and from 4.53 to 3.56 MB for large strings. The host
measurements used Classic-style reallocation and excluded the caller's input.
The parser's immutable and editable trees still overlap during parsing.

The tested platform is the QEMU PowerPC guest described above. See the
[API limits](API.md#limits) and the [release record](RELEASES.md) for the
exact archive and resource hashes.
