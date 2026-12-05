#!/usr/bin/env python3
"""Send one explicit QMP command to the already-running Classic guest."""

import json
import socket
import sys


def exchange(stream, payload):
    stream.write((json.dumps(payload) + "\n").encode())
    while True:
        reply = json.loads(stream.readline())
        if "error" in reply:
            raise RuntimeError(reply["error"])
        if "return" in reply:
            return reply["return"]


def main():
    if len(sys.argv) != 3:
        raise SystemExit("usage: qmp_command.py SOCKET JSON-COMMAND")
    payload = json.loads(sys.argv[2])
    if not isinstance(payload, dict) or "execute" not in payload:
        raise SystemExit("expected a QMP command object")
    with socket.socket(socket.AF_UNIX) as connection:
        connection.settimeout(15)
        connection.connect(sys.argv[1])
        with connection.makefile("rwb", buffering=0) as stream:
            greeting = json.loads(stream.readline())
            if "QMP" not in greeting:
                raise RuntimeError("not a QMP connection")
            exchange(stream, {"execute": "qmp_capabilities"})
            print(json.dumps(exchange(stream, payload)))


if __name__ == "__main__":
    main()
