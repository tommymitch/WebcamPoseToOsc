#!/usr/bin/env python3
"""Shows every message WebcamPoseToOsc sends: its address, how often it arrives and its values.

    python monitor.py [--port 8000]
"""

import argparse
import time

from pythonosc.dispatcher import Dispatcher
from pythonosc.osc_server import BlockingOSCUDPServer

parser = argparse.ArgumentParser()
parser.add_argument("--port", type=int, default=8000)
port = parser.parse_args().port

latest = {}  # address -> values
counts = {}  # address -> messages since the last update


def receive(address, *values):
    latest[address] = values
    counts[address] = counts.get(address, 0) + 1


def describe(values):
    shown = "  ".join(f"{v:.3f}" if isinstance(v, float) else str(v) for v in values[:6])
    return shown + (f"  ... ({len(values)} values)" if len(values) > 6 else "")


dispatcher = Dispatcher()
dispatcher.set_default_handler(receive)
server = BlockingOSCUDPServer(("0.0.0.0", port), dispatcher)
server.timeout = 0.1
updated = time.monotonic()

try:
    while True:
        server.handle_request()
        elapsed = time.monotonic() - updated

        if elapsed >= 0.5:
            print("\033[H\033[J", end="")  # clears the terminal
            print(f"Port {port}, Ctrl-C to stop" if latest else f"Waiting for messages on port {port}...")

            for address in sorted(latest):
                rate = counts.get(address, 0) / elapsed
                print(f"{address:36} {rate:3.0f}/s  {describe(latest[address])}", flush=True)

            counts.clear()
            updated = time.monotonic()
except KeyboardInterrupt:
    pass
