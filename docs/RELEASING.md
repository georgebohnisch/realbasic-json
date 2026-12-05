# Prepare a Classic release

1. Use the [build lock](../release/BUILD-LOCK.json) and
   [Classic build recipe](BUILD.md). Keep the SDK, toolchain, VM and private
   build kit local. Record the code resource hash and actual loader imports.
2. Run the [Classic test matrix](RELEASE-TEST-MATRIX.md) on the exact
   candidate. Check both IDE Run and a saved Classic PowerPC application.
3. Follow [MacBinary packaging](DOWNLOAD-PACKAGING.md) for the download ZIP.
   Attach the versioned MacBinary ZIP as the single GitHub release asset.
   GitHub supplies source archives from the tag. Verify the local source ZIP
   against the [source inventory](../release/SOURCE-ALLOWLIST.txt).
4. Record the artifact hashes and sizes in [releases](RELEASES.md).
   Keep the [release notes](GITHUB-RELEASE-NOTES.md) aligned with the
   test results and distribution terms.

## Distribution terms

The original project code and yyjson have their own MIT terms. The
v0.1.0 candidate uses project-owned runtime code and Apple system imports.
Check the link map for the exact candidate to confirm both Metrowerks
runtime archives are absent. The compiled REALbasic SDK glue is subject
to the SDK's distribution terms. The download's `LICENSE.txt` includes the
Classic binary terms and export-control reference after the project MIT license.
See the [dependency notes](DEPENDENCIES.md) for the build inputs.
