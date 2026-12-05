# Getting started

## Install the plug-in

Use the versioned MacBinary ZIP from the [release record](RELEASES.md).

1. Extract the outer ZIP on a modern computer.
2. Transfer `REALBasic-JSON.bin` unchanged to a writable folder on your
   Classic Mac, then drag it onto StuffIt Expander 6.0.
3. Quit REALbasic. Remove any earlier JSON plug-in. Copy the decoded
   `REALBasic JSON` into the IDE's `Plugins` folder in Finder and reopen REALbasic.

The MacBinary wrapper carries the resource fork and Finder metadata.
Keep the decoded plug-in on a volume that preserves Mac file forks.
See [Classic download packaging](DOWNLOAD-PACKAGING.md) for details.

## Parse your first document

In a new desktop project, add a PushButton and paste this code into
its **Action** event.

```realbasic
Dim doc As JSON
doc = JSON.Parse("{""name"":""Ada"",""items"":[1,2]}")
If doc.IsValid Then
  MsgBox doc.Value("name").StringValue
Else
  MsgBox doc.ErrorMessage + " at byte " + Str(doc.ErrorOffset)
End If
```

Run the project and click the button. It displays **Ada**. To try editing
and pretty output, use the [first document example](../examples/FirstDocument.rb.txt).

For an optional field, `doc.Value("address").Value("city").IsMissing`
is true when either key is absent. An explicit JSON null at the end of the
chain has `IsNull` true.

## Validate JSON

Open [JSON Validator.xml](../examples/JSONValidator.xml) in REALbasic 5.5.5
with the plug-in installed, then run it. The text field starts with Apple
Computer's Infinite Loop address and an array of products. Click **Validate
JSON**, delete the last closing brace, and click **Validate JSON** again.

| Valid input | Invalid input |
| --- | --- |
| ![The editable Classic JSON Validator shows Valid JSON for the Infinite Loop sample](images/json-valid.png) | ![Removing the last brace makes the Classic JSON Validator show Invalid JSON with the byte offset](images/json-invalid.png) |

The app passes UTF-8 to `JSON.Parse` and displays `IsValid`, `ErrorMessage`,
and `ErrorOffset`. The offset is a zero-based byte position in the UTF-8 input.
Use `HasKey` and the type predicates for application-level field checks.

## Where to go next

- [JSON API](API.md) for constructors, typed reads, enumeration, and edits.
- [Verified behavior](STATUS.md) for the tested Classic setup.
- [Build from source](BUILD.md) with your local SDK and CodeWarrior.
