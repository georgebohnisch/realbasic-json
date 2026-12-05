# Verified behavior

## v0.1.0 release candidate

Tested with StuffIt Expander 6.0 and REALbasic 5.5.5 Classic on Mac OS
9.2.1 PowerPC under QEMU.

| Area | Result |
| --- | --- |
| Download | The MacBinary extracted from the ZIP decoded with StuffIt Expander 6.0. The decoded `REALBasic JSON` loaded from the IDE's Plugins folder. |
| CodeWarrior 8.3 build | Zero errors and 1,733 duplicate Apple import warnings. The link map identified project-owned runtime routines, and the PowerPC loader listed `InterfaceLib` as its sole import library. |
| Full API in the IDE | The expanded smoke project passed creation, numeric conversions, enumeration, array and object editing, cloning, a large array round trip, and syntax and UTF-8 rejection. |
| Sustained edits | The reliability project passed 12,000 edits through a detached nested view. It also verified that related views stayed live, releasing a view restored capacity, rejected operations reported an error, and returned text carried the UTF-8 encoding. |
| Standalone | The full smoke and reliability projects both passed as saved Classic PowerPC apps launched from Finder with REALbasic closed. |
| Compatibility | The older smoke project passed `JSON.Parse`, `JSONParse`, `New JSON`, exact numbers, lookup, and output. |
| Examples | The Infinite Loop example appended iBook and displayed the indented result. The [validator](GETTING-STARTED.md#validate-json) accepted that document and reported an error at byte 219 after the closing brace was removed. |
| Host | Strict C89 compilation and sanitizer checks passed, including compaction, view lifetime, and the edit and output limits. The parser also produced permitted outcomes for all 318 cases in the pinned [JSONTestSuite corpus](https://github.com/nst/JSONTestSuite/tree/1ef36fa01286573e846ac449e8683f8833c5b26a/test_parsing). |

The tested platform is the QEMU PowerPC guest described above. See the
[API limits](API.md#limits) and the [release record](RELEASES.md) for the
exact archive and resource hashes.
