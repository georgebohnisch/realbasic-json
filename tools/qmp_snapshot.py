#!/usr/bin/env python3
"""Capture the established QEMU guest without changing its disk or input."""

import argparse
import json
from pathlib import Path
import socket


def command(stream, payload):
    stream.write((json.dumps(payload) + "\n").encode())
    while True:
        message = json.loads(stream.readline())
        if "error" in message:
            raise RuntimeError(message["error"])
        if "return" in message:
            return message["return"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("socket", type=Path)
    parser.add_argument("png", type=Path)
    args = parser.parse_args()
    with socket.socket(socket.AF_UNIX) as connection:
        connection.settimeout(10)
        connection.connect(str(args.socket))
        with connection.makefile("rwb", buffering=0) as stream:
            greeting = json.loads(stream.readline())
            if "QMP" not in greeting:
                raise RuntimeError("Not a QMP socket")
            command(stream, {"execute": "qmp_capabilities"})
            print("status:", command(stream, {"execute": "query-status"}))
            print("image:", command(stream, {"execute": "screendump", "arguments": {
                "filename": str(args.png), "format": "png"}}))


if __name__ == "__main__":
    main()
