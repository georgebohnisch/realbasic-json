#!/usr/bin/env python3
"""Make a disposable REALbasic 5.5.5 XML project from a local donor.

The donor is a private throwaway project exported by the guest IDE. The
generated project is test input, not a redistributable SDK sample.
"""

import argparse
from pathlib import Path
import xml.etree.ElementTree as ET


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--donor", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--source", type=Path, default=(
        Path(__file__).resolve().parents[1] / "tests/JSONSmoke.rb.txt"
    ), help="REALbasic statements for the test button")
    parser.add_argument("--name", default="RBJSON Smoke",
                        help="Unique Classic application name (up to 31 ASCII characters)")
    args = parser.parse_args()
    if args.out.exists() or args.out.suffix.lower() != ".xml":
        parser.error("output must be a new .xml path")
    if (not args.name.isascii() or not args.name.isprintable()
            or not 1 <= len(args.name) <= 31 or ":" in args.name):
        parser.error("name must be 1–31 printable ASCII characters without a colon")

    root = ET.parse(args.donor).getroot()
    if root.tag != "RBProject" or root.get("version") != "5.5.5":
        parser.error("donor must be a REALbasic 5.5.5 XML project")
    for block in list(root):
        if block.findtext("ObjName") == "Class1":
            root.remove(block)
    project = root.find("./block[@type='Project']")
    window = root.find("./block[@type='Window']")
    if project is None or window is None:
        parser.error("donor must contain a Project and Window")
    project.find("BuildMacName").text = args.name
    window.find("./PropertyVal[@Name='Title']").text = args.name
    window.find("./Control/PropertyVal[@Name='Caption']").text = "Run JSON"
    source = window.find("./ControlBehavior/HookInstance/ItemSource")
    if source is None:
        parser.error("donor must contain a PushButton Action")
    for line in source.findall("SourceLine"):
        source.remove(line)
    for selection in ("StartSelRow", "StartSelCol", "EndSelRow", "EndSelCol"):
        source.find(selection).text = "0"
    lines = ["Sub Action()"]
    lines.extend(line.strip() for line in args.source.read_text().splitlines())
    lines.append("End Sub")
    for line in lines:
        ET.SubElement(source, "SourceLine").text = line
    ET.indent(root, space=" ")
    data = '<?xml version="1.0"?>\n' + ET.tostring(
        root, encoding="unicode", short_empty_elements=False
    )
    args.out.write_bytes(data.replace("\n", "\r").encode("ascii"))
    print(args.out)


if __name__ == "__main__":
    main()
