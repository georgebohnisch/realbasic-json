# Release records

## v0.1.0 candidate

| Item | Value |
| --- | --- |
| Source snapshot | `realbasic-json-v0.1.0-source.zip`, built from the [source inventory](../release/SOURCE-ALLOWLIST.txt) |
| Build inputs | [Classic build lock](../release/BUILD-LOCK.json), 21 staged inputs and 10 ordered link entries |
| PowerPC loader imports | `InterfaceLib` only. The link map resolves the C and compiler runtime routines to project sources. |
| Classic resource fork | 131,790 bytes, SHA-256 `967f656ba5564028ade78376417d45578ac1e8772cdef32cb177475095253f9a` |
| Inner `REALBasic-JSON.bin` | 131,968 bytes, SHA-256 `7d7d4bc1df5647fe2ef3b30db6c60128ff86d945486b84eb1c45f4387f328c28` |
| Outer `REALBasic-JSON-v0.1.0.zip` | 136,395 bytes, SHA-256 `f29a99cf8b591ce1193587e8d54e2ad4ddb4eba528a35567eeec3b2105728c59` |

The installed file from StuffIt Expander 6.0 preserved the original forks
and `RBPl/RBv2` metadata. The exact MacBinary passed
[IDE and standalone verification](STATUS.md) on Mac OS 9.2.1. The
finished ZIP was checked for its member bytes and checksums.

The local artifacts are in `build/v0.1.0/`. `SHA256SUMS.txt` in that folder
identifies the source and binary ZIPs. See the
[distribution terms](RELEASING.md#distribution-terms) for the binary
candidate and [installation](GETTING-STARTED.md) for Classic use.
