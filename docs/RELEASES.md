# Release records

## v0.1.0 candidate

| Item | Value |
| --- | --- |
| Source snapshot | `realbasic-json-v0.1.0-source.zip`, built from the [source inventory](../release/SOURCE-ALLOWLIST.txt) |
| Build inputs | [Classic build lock](../release/BUILD-LOCK.json), 21 staged inputs and 10 ordered link entries |
| PowerPC loader imports | `InterfaceLib` only. The link map resolves the C and compiler runtime routines to project sources. |
| Classic resource fork | 127,982 bytes, SHA-256 `1d5911e602023b57840192ff0e14c31ff4f2541049567310e79f795e4eb6705d` |
| Inner `REALBasic-JSON.bin` | 128,128 bytes, SHA-256 `e66a7a95f1fae2a64d5212e986798e4fea3df86bc16133534144c43a607e1e07` |
| Outer `REALBasic-JSON-v0.1.0.zip` | 132,555 bytes, SHA-256 `a964387d5fe481b23bb646ccabe7b88bcb6797e8017ad3ab7424c96e05424d5c` |

The installed file from StuffIt Expander 6.0 preserved the original forks
and `RBPl/RBv2` metadata. The exact MacBinary passed
[IDE and standalone verification](STATUS.md) on Mac OS 9.2.1. The
finished ZIP was checked for its member bytes and checksums.

The local artifacts are in `build/v0.1.0/`. `SHA256SUMS.txt` in that folder
identifies the source and binary ZIPs. See the
[distribution terms](RELEASING.md#distribution-terms) for the binary
candidate and [installation](GETTING-STARTED.md) for Classic use.
