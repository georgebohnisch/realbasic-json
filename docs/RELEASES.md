# Release records

## v0.1.0 candidate

| Item | Value |
| --- | --- |
| Source snapshot | `realbasic-json-v0.1.0-source.zip`, built from the [source inventory](../release/SOURCE-ALLOWLIST.txt) |
| Build inputs | [Classic build lock](../release/BUILD-LOCK.json), 21 staged inputs and 10 ordered link entries |
| PowerPC loader imports | `InterfaceLib` only. The link map resolves the C and compiler runtime routines to project sources. |
| Classic resource fork | 132,158 bytes, SHA-256 `37cae1c595f67a15a18ae2d1109bd0b8fe516f01faaba9295253232d0f14b121` |
| Inner `REALBasic-JSON.bin` | 132,352 bytes, SHA-256 `64c46d2b6f986f46892bc275f105f2ccc4288662e744334d5062e3c6389d2f40` |
| Outer `REALBasic-JSON-v0.1.0.zip` | 136,904 bytes, SHA-256 `55356ace992d4de98c00baec14afe604770bb819297beefe72f5daa0a58d1e55` |

The installed file from StuffIt Expander 6.0 preserved the original forks
and `RBPl/RBv2` metadata. The exact MacBinary passed
[IDE and standalone verification](STATUS.md) on Mac OS 9.2.1. The
finished ZIP was checked for its member bytes and checksums.

The local artifacts are in `build/v0.1.0/`. `SHA256SUMS.txt` in that folder
identifies the source and binary ZIPs. See the
[distribution terms](RELEASING.md#distribution-terms) for the binary
candidate and [installation](GETTING-STARTED.md) for Classic use.
