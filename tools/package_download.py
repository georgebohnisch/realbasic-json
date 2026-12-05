#!/usr/bin/env python3
"""Prepare local MacBinary download and source ZIPs for REALBasic JSON."""

import argparse
import hashlib
import os
from pathlib import Path, PurePosixPath
import re
import stat
import subprocess
import tempfile
import zipfile

from package_macbinary import fresh_destination, metadata, package, verify_blob

ROOT = Path(__file__).resolve().parents[1]
BINARY_NAME = "REALBasic-JSON.bin"
FIXED_DATE = (1980, 1, 1, 0, 0, 0)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def write_archive(path, members, compression):
    mode = stat.S_IFREG | 0o644
    with zipfile.ZipFile(path, "x", allowZip64=False) as archive:
        for name, data in members.items():
            info = zipfile.ZipInfo(name, FIXED_DATE)
            info.create_system = 3
            info.external_attr = mode << 16
            archive.writestr(info, data, compress_type=compression)

    with zipfile.ZipFile(path) as archive:
        if (archive.namelist() != list(members) or archive.comment
                or archive.testzip() is not None):
            raise ValueError("ZIP inventory or CRC verification failed")
        for info in archive.infolist():
            if (info.date_time != FIXED_DATE or info.compress_type != compression
                    or info.create_system != 3 or info.external_attr >> 16 != mode
                    or info.extra or info.comment or info.flag_bits or info.is_dir()):
                raise ValueError(f"Unexpected ZIP member metadata: {info.filename}")
            if archive.read(info) != members[info.filename]:
                raise ValueError(f"ZIP member differs from source: {info.filename}")


def build_download(plugin, destination):
    profile = metadata(plugin)
    with tempfile.TemporaryDirectory(prefix="rbjson-download-", dir=destination.parent) as work:
        temporary = Path(work)
        transport = temporary / BINARY_NAME
        package(plugin, transport)
        binary = transport.read_bytes()
        verify_blob(binary, *profile)
        if profile != metadata(plugin):
            raise ValueError("plug-in changed during packaging")

        notices = (ROOT / "release" / "THIRD-PARTY-NOTICES.txt").read_bytes()
        yyjson_license = (ROOT / "third_party" / "yyjson" / "LICENSE").read_bytes()
        project_license = (ROOT / "LICENSE").read_bytes()
        binary_terms = (ROOT / "release" / "CLASSIC-BINARY-TERMS.txt").read_bytes()
        members = {
            BINARY_NAME: binary,
            "Read Me.txt": (ROOT / "release" / "CLASSIC-README.txt").read_bytes(),
            "LICENSE.txt": project_license + b"\n" + binary_terms,
            "Third-Party Notices.txt": notices + b"\n" + yyjson_license,
        }
        members["SHA256SUMS.txt"] = "".join(
            f"{sha(data)}  {name}\r\n" for name, data in members.items()
        ).encode("ascii")
        output = temporary / destination.name
        write_archive(output, members, zipfile.ZIP_STORED)
        os.link(output, destination)


def source_members(version):
    allowlist = ROOT / "release" / "SOURCE-ALLOWLIST.txt"
    members = {}
    for name in allowlist.read_text(encoding="ascii").splitlines():
        relative = PurePosixPath(name)
        source = ROOT / relative
        key = f"realbasic-json-{version}/{name}"
        if (not name or relative.is_absolute() or ".." in relative.parts
                or name != relative.as_posix() or source.resolve() != source
                or not source.is_file() or key in members):
            raise ValueError(f"invalid source inventory entry: {name!r}")
        members[key] = source.read_bytes()
    if not members:
        raise ValueError("source inventory is empty")
    return members


def build_source(version, destination):
    members = source_members(version)
    with tempfile.TemporaryDirectory(prefix="rbjson-source-", dir=destination.parent) as work:
        output = Path(work) / destination.name
        write_archive(output, members, zipfile.ZIP_DEFLATED)
        os.link(output, destination)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest="mode", required=True)
    download = modes.add_parser("download")
    download.add_argument("plugin", type=Path)
    download.add_argument("destination", type=Path)
    source = modes.add_parser("source")
    source.add_argument("version")
    source.add_argument("destination", type=Path)
    args = parser.parse_args()
    try:
        destination = fresh_destination(args.destination, ".zip")
        if args.mode == "download":
            build_download(args.plugin, destination)
        else:
            if not re.fullmatch(r"v[0-9]+\.[0-9]+\.[0-9]+", args.version):
                raise ValueError("version must look like v0.1.0")
            build_source(args.version, destination)
    except (ValueError, OSError, subprocess.CalledProcessError, zipfile.BadZipFile) as error:
        parser.exit(1, f"Packaging stopped: {error}\n")
    print(f"{sha(destination.read_bytes())}  {destination.name}")


if __name__ == "__main__":
    main()
