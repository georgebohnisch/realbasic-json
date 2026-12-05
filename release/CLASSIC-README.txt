REALBasic JSON
Classic PowerPC plug-in for REALbasic 5.5.5

1. Extract the outer ZIP on a modern computer.
2. Transfer REALBasic-JSON.bin unchanged to a writable folder on the
   Classic Mac. Open it with StuffIt Expander to decode the MacBinary file.
3. Quit REALbasic and remove any earlier REALBasic JSON or JSON Lab from
   Plugins. Copy the decoded REALBasic JSON there using Classic Finder.
4. Relaunch REALbasic. In a PushButton Action, try:

   Dim doc As JSON
   doc = JSON.Parse("{""name"":""Avya""}")
   If doc.IsValid Then MsgBox doc.Value("name").StringValue

The MacBinary file carries the resource fork required by Classic Mac OS.
SHA256SUMS.txt identifies the contents of this download.

Use IsMissing to check for a missing key or index in a chained lookup.
Use IsNull to check for an explicit JSON null value.

See the project README and API guide for UTF-8 handling, limits, and examples.
Keep LICENSE.txt and Third-Party Notices.txt with the plug-in. They contain
the project license, Classic binary terms, and component notices.
