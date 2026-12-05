# Classic download packaging

The versioned ZIP uses the same MacBinary III transport as REALBasic TLS.
MacBinary carries the data fork, resource fork, and Finder type and creator.
The outer ZIP contains one plug-in, installation text, the project MIT license
with the Classic binary terms, third-party notices, and a member checksum list.

## Prepare the ZIP

Use macOS, Python 3.11 or later, and the exact tested fork-bearing file.
The build recipe produces `REALBasic JSON`. Use a fork-preserving copy
when moving it to a staging directory.

```sh
ditto --rsrc '/path/to/build/REALBasic JSON' '/path/to/stage/REALBasic JSON'
python3 -B tools/package_download.py download \
  '/path/to/stage/REALBasic JSON' '/path/to/REALBasic-JSON-v0.1.0.zip'
python3 -B tools/package_download.py source v0.1.0 \
  '/path/to/realbasic-json-v0.1.0-source.zip'
```

Use existing output directories and fresh filenames. The download tool
checks the `PLPC` 128 PowerPC resource and `RBPl/RBv2` metadata, runs a
MacBinary decode on the host, and verifies the finished ZIP and member
checksums. The source tool reads only the
[release source inventory](../release/SOURCE-ALLOWLIST.txt).

The versioned MacBinary ZIP is the GitHub release attachment. The source ZIP
and outer checksum list are local verification artifacts. GitHub generates
source archives from the tagged commit.

## Install and verify in Classic

1. Extract the ZIP on a modern computer. Transfer `REALBasic-JSON.bin`
   unchanged to a writable folder on the Classic Mac.
2. Drag the `.bin` onto StuffIt Expander 6.0 or open it from Expander.
   The result is `REALBasic JSON` with a Classic resource fork.
3. Quit REALbasic, replace any older JSON plug-in in `Plugins`, and reopen
   REALbasic.
4. Run the [Classic test matrix](RELEASE-TEST-MATRIX.md) using the decoded
   plug-in. Record the inner MacBinary hash and outer ZIP hash separately.

See [release records](RELEASES.md) for the exact tested files.
