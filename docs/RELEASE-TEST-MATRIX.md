# Classic release test matrix

Use the MacBinary extracted from the proposed download ZIP. Install one
JSON plug-in in the Classic test environment.

| Area | Check |
| --- | --- |
| Build | Match the locked source kit and ordered links. Review the CodeWarrior link map and Classic PowerPC loader imports. |
| Package | Host round-trip preserves both forks and Finder type and creator. Member checksums match the ZIP. |
| Install | StuffIt Expander 6.0 decodes the exact candidate. REALbasic loads the decoded file from Plugins. |
| Compatibility | `JSONSmoke.rb.txt` exercises `JSON.Parse`, `JSONParse`, `New JSON`, exact number tokens, nested lookup, and both output formats. |
| Construction and edits | `JSONFullSmoke.rb.txt` exercises constructors, scalar reads, numeric conversions including large integers and subnormal Doubles, enumeration, keyed and indexed assignment, array growth, clone, and an embedded NUL round trip. |
| Chained lookups | `JSONFullSmoke.rb.txt` walks through missing keys and indexes, distinguishes missing from explicit null and parse errors, and checks that writing or inserting a missing result reports an error. |
| Sustained editing and encoding | `JSONReliability.rb.txt` exercises 12,000 repeated edits, attached and detached nested views, storage reclamation after releasing a view, diagnostics for rejected edits and serialization, and UTF-8 tags for keys, values, and output. |
| Replacements at the storage limit | `JSONReliability.rb.txt` replaces 64 KiB object members and array elements in place. A held view keeps the old value live and forces a clean rejection. The replacement succeeds once the view is released. |
| Indexed traversal and exact conversion | `JSONTraversal.rb.txt` exercises sequential indexed reads, cursor invalidation after alias edits and compaction, exact Integer conversion, large parsed strings held across compaction, and explicit MacRoman conversion. |
| Validation | Use the full smoke project for malformed syntax and invalid UTF-8. In the validator example, validate the default sample, delete its final brace, and validate again. |
| Standalone | Build saved Classic PowerPC apps with the full smoke, reliability, and traversal projects. Quit REALbasic and run the saved applications from Finder. |
| Host core | Run the C89 sanitizer check for parse errors, UTF-8, duplicate members, independent copies, and storage and depth limits. |

Record the observed result and tested environment in [Status](STATUS.md)
and the file hashes in the [release record](RELEASES.md).
