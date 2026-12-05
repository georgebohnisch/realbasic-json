# Dependency and distribution notes

`third_party/yyjson/yyjson.c` and `yyjson.h` come from yyjson 0.11.1 by
YaoYuan, under the MIT license in `third_party/yyjson/LICENSE`. The pinned
0.11.1 source archive SHA-256 is
`610a38a5e59192063f5f581ce0c3c1869971c458ea11b58dfe00d1c8269e255d`.
The vendored header has one Classic CodeWarrior compatibility change: when
`__MWERKS__` reports a 32-bit `unsigned long`, its fallback 32-bit typedefs
prefer `unsigned long` and `signed long`. This avoids a conflicting `uint32_t`
declaration from the Classic headers. The source is otherwise pinned, and
`json_build_config.h` disables yyjson features outside the C89 Classic target.

yyjson's MIT notice must accompany copies or substantial portions of its
source or the plug-in. The REALbasic 5.5.5 Plugins SDK, CodeWarrior and Apple
headers/libraries are private inputs supplied by their owners. The staging
tool copies them only to a private build folder outside this source tree.
No TLS code or library is linked into JSON.

## Classic build components

The locked build links the local REALbasic SDK glue and Apple import
libraries. It uses the Classic Memory Manager for allocation and yyjson's
built-in decimal conversion. The project provides the C functions and
PowerPC compiler support it uses in
[`ClassicRuntime.c`](../src/ClassicRuntime.c) and
[`ClassicCFM.c`](../src/ClassicCFM.c). Those files adapt the MIT-licensed
runtime approach from REALBasic TLS and are built as part of JSON.
The finished PowerPC fragment imports `InterfaceLib`. See the
[ordered build inputs](../release/BUILD-LOCK.json).

The original project license covers JSON-authored source and tooling.
The compiled REALbasic SDK glue retains its owner's terms. The SDK license
addresses compiled sample code in section 2 and export in section 9. The
candidate download includes yyjson's full MIT notice and identifies the SDK
glue. See the
[release checklist](RELEASING.md#distribution-terms).
