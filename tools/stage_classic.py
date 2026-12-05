#!/usr/bin/env python3
"""Stage a private Classic PPC CodeWarrior kit from a locally licensed SDK."""

import argparse
import copy
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
TARGET = "RBJSONClassic"
PRODUCT = "REALBasic JSON"
LIBS = ("InterfaceLib", "ThreadsLib", "MathLib", "CarbonLib")
SOURCES = (
    "JSONPlugin.cpp", "json_core.c", "ClassicRuntime.c", "ClassicCFM.c",
)
LINK_INPUTS = ("PluginMain.cpp", *SOURCES, "yyjson.c", *LIBS)
SDK_HEADERS = (
    "rb_plugin.h", "REALplugin.h", "68kHeader.h", "CarbonHeaders.h",
    "RBCarbonHeaders.h", "LinuxHeader.h", "WinHeader++.h", "winheader.h",
)


def project_xml(template: Path) -> bytes:
    source = ET.parse(template).getroot().find("TARGETLIST/TARGET")
    if source is None or source.findtext("NAME") is None:
        raise ValueError("Need a CodeWarrior-exported Classic PPC SDK project")
    target = copy.deepcopy(source)
    target.find("NAME").text = TARGET
    settings = {node.findtext("NAME"): node for node in target.find("SETTINGLIST")}
    if settings["MWLinker_PPC_mainname"].findtext("VALUE") != "main":
        raise ValueError("The Classic target must use the main CFM entry point")
    for key, value in {
        "Targetname": TARGET,
        "MWFrontEnd_C_prefixname": "MixedPrefix.h",
        "CodeCompletionPrefixFileName": "MixedPrefix.h",
        "MWProject_PPC_outfile": PRODUCT,
        "MWProject_PPC_filetype": "RBPl",
        "MWProject_PPC_rsrctype": "PLPC",
        "MWProject_PPC_rsrcheader": "Native",
        "MWLinker_PPC_linkmap": "1",
    }.items():
        if key not in settings:
            raise ValueError(f"Classic target has no {key} setting")
        settings[key].find("VALUE").text = value
    paths = settings.get("UserSearchPaths")
    if paths is not None:
        for child in paths.findall("SETTING")[1:]:
            paths.remove(child)
    for tag in ("FILELIST", "LINKORDER"):
        old = target.find(tag)
        if old is not None:
            target.remove(old)
    filelist = ET.SubElement(target, "FILELIST")
    linkorder = ET.SubElement(target, "LINKORDER")
    project = ET.Element("PROJECT")
    ET.SubElement(project, "TARGETLIST").append(target)
    ET.SubElement(ET.SubElement(project, "TARGETORDER"), "ORDEREDTARGET").append(
        ET.Element("NAME")
    )
    project.find("TARGETORDER/ORDEREDTARGET/NAME").text = TARGET
    group = ET.SubElement(ET.SubElement(project, "GROUPLIST"), "GROUP")
    ET.SubElement(group, "NAME").text = "REALbasic JSON"
    for name in LINK_INPUTS:
        kind = "Library" if name in LIBS else "Text"
        file_node = ET.SubElement(filelist, "FILE")
        for container in (file_node, ET.SubElement(linkorder, "FILEREF"),
                          ET.SubElement(group, "FILEREF")):
            if container is not file_node and container is group[-1]:
                ET.SubElement(container, "TARGETNAME").text = TARGET
            ET.SubElement(container, "PATHTYPE").text = "Name"
            ET.SubElement(container, "PATH").text = name
            ET.SubElement(container, "PATHFORMAT").text = "MacOS"
        ET.SubElement(file_node, "FILEKIND").text = kind
        ET.SubElement(file_node, "FILEFLAGS").text = "Debug"
    ET.indent(project, space="  ")
    preamble = ('<?xml version="1.0" encoding="UTF-8" standalone="yes" ?>\n'
                '<?codewarrior exportversion="1.0.1" ideversion="5.0" ?>\n')
    return (preamble + ET.tostring(project, encoding="unicode",
                                  short_empty_elements=False)).replace("\n", "\r").encode()


def stage(sdk: Path, template: Path, out: Path, lock: Path | None = None) -> None:
    out = out.resolve()
    if out.exists() or out.is_relative_to(ROOT):
        raise ValueError("Use a new private output directory outside this source tree")
    sdk = sdk.resolve()
    paths: dict[str, Path] = {}
    for name in SDK_HEADERS:
        paths[f"Includes/{name}"] = sdk / "Includes" / name
    paths["Glue Code/PluginMain.cpp"] = sdk / "Glue Code" / "PluginMain.cpp"
    for name in (*SOURCES, "json_core.h", "json_build_config.h", "MixedPrefix.h"):
        paths[name if name == "MixedPrefix.h" else
              ("Includes/" if name.endswith(".h") else "Sources/") + name] = ROOT / "src" / name
    for name in ("yyjson.c", "yyjson.h"):
        paths[("Sources/" if name.endswith(".c") else "Includes/") + name] = (
            ROOT / "third_party" / "yyjson" / name
        )
    paths["dependency-notices/yyjson-LICENSE"] = ROOT / "third_party" / "yyjson" / "LICENSE"
    paths["JSONSmoke.rb.txt"] = ROOT / "tests" / "JSONSmoke.rb.txt"
    paths["RBJSONClassic.xml"] = template.resolve()
    for path in paths.values():
        if not path.is_file():
            raise ValueError(f"Missing local input: {path}")
    inputs = {relative: path.read_bytes() for relative, path in paths.items()
              if relative != "RBJSONClassic.xml"}
    inputs["RBJSONClassic.xml"] = project_xml(template)
    hashes = {name: hashlib.sha256(data).hexdigest() for name, data in sorted(inputs.items())}
    if lock is not None:
        expected = json.loads(lock.read_text(encoding="utf-8"))
        locked = expected["files"]
        changed = sorted(name for name in hashes.keys() | locked.keys()
                         if hashes.get(name) != locked.get(name))
        if changed:
            raise ValueError("Build lock differs for: " + ", ".join(changed))
        if list(LINK_INPUTS) != expected["link_inputs"]:
            raise ValueError("Link inputs differ from the build lock")

    out.mkdir(parents=True)
    for relative, data in inputs.items():
        destination = out / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_bytes(data)
    (out / "BUILD-MANIFEST.json").write_text(json.dumps({
        "purpose": "private Classic PPC proof; do not distribute",
        "yyjson_tag": "0.11.1",
        "product": PRODUCT,
        "files": hashes,
        "link_inputs": LINK_INPUTS,
    }, indent=2) + "\n")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk", required=True, type=Path)
    parser.add_argument("--template", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--lock", type=Path, help="require the exact staged hashes and ordered link inputs")
    args = parser.parse_args()
    stage(args.sdk, args.template, args.out, args.lock)
    print(f"Staged private Classic project at {args.out}")


if __name__ == "__main__":
    main()
