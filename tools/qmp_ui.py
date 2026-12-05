#!/usr/bin/env python3
"""Drive the established QEMU display for private guest build verification."""

import argparse
import json
from pathlib import Path
import socket
import time


def command(stream, payload):
    stream.write((json.dumps(payload) + "\n").encode())
    while True:
        reply = json.loads(stream.readline())
        if "error" in reply:
            raise RuntimeError(reply["error"])
        if "return" in reply:
            return reply["return"]


def move(stream, x, y):
    events = []
    for axis, value in (("x", x), ("y", y)):
        if value:
            events.append({"type": "rel", "data": {"axis": axis, "value": value}})
    if events:
        command(stream, {"execute": "input-send-event", "arguments": {"events": events}})


def move_in_steps(stream, x, y):
    while x or y:
        dx = max(-50, min(50, x))
        dy = max(-50, min(50, y))
        move(stream, dx, dy)
        x -= dx
        y -= dy
        time.sleep(0.03)


def move_from_corner(stream, x, y):
    move(stream, -2000, 0)
    move(stream, 0, -2000)
    time.sleep(0.2)
    move(stream, x, 0)
    move(stream, 0, y)


def absolute(stream, x, y):
    if not (0 <= x <= 1023 and 0 <= y <= 767):
        raise ValueError("screen coordinates outside 1024x768")
    command(stream, {"execute": "input-send-event", "arguments": {"events": [
        {"type": "abs", "data": {"axis": "x", "value": round(x * 32767 / 1023)}},
        {"type": "abs", "data": {"axis": "y", "value": round(y * 32767 / 767)}}
    ]}})


def click(stream, count):
    for _ in range(count):
        for down in (True, False):
            command(stream, {"execute": "input-send-event", "arguments": {
                "events": [{"type": "btn", "data": {"button": "left", "down": down}}]}})
            time.sleep(0.08)


def button(stream, down):
    command(stream, {"execute": "input-send-event", "arguments": {
        "events": [{"type": "btn", "data": {"button": "left", "down": down}}]}})


def key(stream, codes):
    command(stream, {"execute": "send-key", "arguments": {
        "keys": [{"type": "qcode", "data": code} for code in codes.split("+")],
        "hold-time": 60}})


def type_file(stream, path):
    plain = {
        "#": "shift+3", "{": "shift+bracket_left", "}": "shift+bracket_right",
        " ": "spc", "\n": "ret", ".": "dot", ",": "comma",
        ":": "shift+semicolon", ";": "semicolon", '"': "shift+apostrophe",
        "'": "apostrophe", "(": "shift+9", ")": "shift+0",
        "=": "equal", "+": "shift+equal", "-": "minus",
        "_": "shift+minus", "/": "slash", "<": "shift+comma",
        ">": "shift+dot", "!": "shift+1", "&": "shift+7",
        "?": "shift+slash", "[": "bracket_left", "]": "bracket_right",
    }
    for character in Path(path).read_text():
        codes = plain.get(character, ("shift+" + character.lower())
                          if character.isupper() else character)
        key(stream, codes)
        time.sleep(0.45 if character == "\n" else 0.16)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("socket", type=Path)
    parser.add_argument("actions", help='JSON list: {"move":[dx,dy]}, {"click":2}, {"key":"meta+o"}')
    parser.add_argument("png", type=Path)
    args = parser.parse_args()
    actions = json.loads(args.actions)
    with socket.socket(socket.AF_UNIX) as connection:
        connection.settimeout(15)
        connection.connect(str(args.socket))
        with connection.makefile("rwb", buffering=0) as stream:
            greeting = json.loads(stream.readline())
            if "QMP" not in greeting:
                raise RuntimeError("not a QMP connection")
            command(stream, {"execute": "qmp_capabilities"})
            for action in actions:
                if "move" in action:
                    move(stream, *action["move"])
                elif "move_abs" in action:
                    move_from_corner(stream, *action["move_abs"])
                elif "absolute" in action:
                    absolute(stream, *action["absolute"])
                elif "click" in action:
                    click(stream, action["click"])
                elif "button" in action:
                    button(stream, action["button"])
                elif "key" in action:
                    key(stream, action["key"])
                elif "type_file" in action:
                    type_file(stream, action["type_file"])
                elif "snapshot" in action:
                    command(stream, {"execute": "screendump", "arguments": {
                        "filename": action["snapshot"], "format": "png"}})
                else:
                    raise ValueError(f"unknown action {action}")
                time.sleep(0.2)
            time.sleep(0.5)
            command(stream, {"execute": "screendump", "arguments": {
                "filename": str(args.png), "format": "png"}})
    print(args.png)


if __name__ == "__main__":
    main()
