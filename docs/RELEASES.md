# Release records

## v0.1.0 candidate

| Item | Value |
| --- | --- |
| Source snapshot | `realbasic-json-v0.1.0-source.zip`, built from the [source inventory](../release/SOURCE-ALLOWLIST.txt) |
| Build inputs | [Classic build lock](../release/BUILD-LOCK.json), 21 staged inputs and 10 ordered link entries |
| PowerPC loader imports | `InterfaceLib` only. The link map resolves the C and compiler runtime routines to project sources. |
| Classic resource fork | 133,166 bytes, SHA-256 `a3313d12bdfd312e32693add4a35443ec62fec762994b8d7b89797c0ac470386` |
| Inner `REALBasic-JSON.bin` | 133,376 bytes, SHA-256 `7159ea36ce09f2b779e27af42ad7f4e8feea1df6615983f204bc3c74de9ae5e2` |
| Outer `REALBasic-JSON-v0.1.0.zip` | 138,367 bytes, SHA-256 `7f54073b09080907a847a1ce7dedd4b84e076521392187a52364ff09dbfad01d` |

The installed file from StuffIt Expander 6.0 preserved the original forks
and `RBPl/RBv2` metadata. The MacBinary that passed [IDE and standalone verification](STATUS.md) on
Mac OS 9.2.1 is byte-identical to the one inside the final ZIP. The
finished outer ZIP was checked on the host for its layout, member bytes,
and checksums.

The local artifacts are in `build/v0.1.0/`. `SHA256SUMS.txt` in that folder
identifies the source and binary ZIPs. See the
[distribution terms](RELEASING.md#distribution-terms) for the binary
candidate and [installation](GETTING-STARTED.md) for Classic use.
