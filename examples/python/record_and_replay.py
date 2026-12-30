#!/usr/bin/env python3
"""Records what WebcamPoseToOsc sends, and plays it back later without a camera.

    python record_and_replay.py record take1.osc
    python record_and_replay.py play take1.osc --loop

Useful for building a patch without waving at the camera all day, or for repeating exactly the
same movement. It needs no extra packages.
"""

import argparse
import socket
import struct
import time

HEADER = struct.Struct("<dI")  # seconds since the start, size of the message

parser = argparse.ArgumentParser()
parser.add_argument("action", choices=["record", "play"])
parser.add_argument("file")
parser.add_argument("--port", type=int, default=8000)
parser.add_argument("--host", default="127.0.0.1", help="where to play to")
parser.add_argument("--loop", action="store_true", help="play again and again")
options = parser.parse_args()
udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)


def record():
    udp.bind(("0.0.0.0", options.port))
    udp.settimeout(0.2)  # so that Ctrl-C works on Windows
    start, count = None, 0

    with open(options.file, "xb") as file:  # x: never replaces an earlier take
        print(f"Recording port {options.port}, Ctrl-C to stop", flush=True)
        try:
            while True:
                try:
                    message = udp.recv(65535)
                except TimeoutError:
                    continue

                now = time.monotonic()
                start = now if start is None else start
                file.write(HEADER.pack(now - start, len(message)) + message)
                count += 1
        except KeyboardInterrupt:
            print(f"\n{count} messages in {options.file}")


def load():
    messages = []
    with open(options.file, "rb") as file:
        while len(header := file.read(HEADER.size)) == HEADER.size:
            seconds, size = HEADER.unpack(header)
            messages.append((seconds, file.read(size)))
    return messages


def play():
    messages = load()
    print(f"Playing {len(messages)} messages to {options.host} port {options.port}, Ctrl-C to stop", flush=True)

    while messages:
        start = time.monotonic()

        for seconds, message in messages:
            time.sleep(max(0.0, start + seconds - time.monotonic()))
            udp.sendto(message, (options.host, options.port))

        if not options.loop:
            break

        time.sleep(0.03)  # about one frame


try:
    record() if options.action == "record" else play()
except FileExistsError:
    raise SystemExit(f"{options.file} already exists: choose another name")
except KeyboardInterrupt:
    pass
