# JSON for Classic Mac OS v0.1.0

Parse, edit, and write JSON in REALbasic projects on Classic PowerPC. One
plug-in provides the `JSON` class for both documents and nested values.

- Parse with `JSON.Parse(text)` and report syntax or UTF-8 errors with byte offsets.
- Chain object and array lookups. Use `IsMissing` for an absent value and
  `IsNull` for explicit JSON null.
- Edit objects and arrays while preserving live nested views. Write compact
  or indented JSON and retain the original spelling of numbers.

## Install

Download `REALBasic-JSON-v0.1.0.zip`, extract it, and transfer
`REALBasic-JSON.bin` unchanged to a writable folder on the Classic Mac.
Expand the MacBinary with StuffIt Expander 6, then place the decoded
`REALBasic JSON` in REALbasic's `Plugins` folder and restart the IDE.
Remove any older copy of the plug-in first.

Use the named ZIP asset for installation. Keep the included license and
third-party notices with the download.

## Compatibility

Tested with REALbasic 5.5.5 Classic on Mac OS 9.2.1 (PowerPC under QEMU), in
the IDE and as saved PowerPC apps. The build uses project-owned runtime code
and Classic system imports.

Outer ZIP SHA-256

`7f54073b09080907a847a1ce7dedd4b84e076521392187a52364ff09dbfad01d`
