#!/usr/bin/env python3
"""Turns movement into MIDI, for Ableton Live or any other music software.

    python osc_to_midi.py [--port 8000] [--midi "name of a MIDI output"]

On macOS and Linux it makes a MIDI port called WebcamPoseToOsc, to choose as an input in your
music software. Windows can't do that: install a virtual MIDI cable such as loopMIDI, and
give its name with --midi.

Edit CONTROLS and NOTES below to change what does what.
"""

import argparse

import mido
from pythonosc.dispatcher import Dispatcher
from pythonosc.osc_server import BlockingOSCUDPServer

INDEX_FINGER_TIP = 8
X, Y = 0, 1
JAW_OPEN, SMILE_LEFT = 25, 44

# (address, which of its values, value for 0, value for 127, MIDI controller)
CONTROLS = [
    ("/hand/right/landmarks", 3 * INDEX_FINGER_TIP + X, 0.0, 1.0, 20),
    ("/hand/right/landmarks", 3 * INDEX_FINGER_TIP + Y, 1.0, 0.0, 21),  # y points down
    ("/hand/left/landmarks", 3 * INDEX_FINGER_TIP + Y, 1.0, 0.0, 22),
    ("/face/expressions", SMILE_LEFT, 0.0, 1.0, 23),
    ("/face/expressions", JAW_OPEN, 0.0, 0.7, 24),
]

# A note plays for as long as the right hand holds the gesture.
NOTES = {"Closed_Fist": 36, "Open_Palm": 38, "Victory": 40, "Thumb_Up": 41, "Pointing_Up": 43}

parser = argparse.ArgumentParser()
parser.add_argument("--port", type=int, default=8000)
parser.add_argument("--midi", help="name of an existing MIDI output")
options = parser.parse_args()
output = mido.open_output(options.midi) if options.midi else mido.open_output("WebcamPoseToOsc", virtual=True)

sent = {}  # controller -> last value, so that only changes are sent
playing = None


def send_controls(address, *values):
    for control_address, index, low, high, controller in CONTROLS:
        if control_address == address:
            amount = min(max((values[index] - low) / (high - low), 0.0), 1.0)
            value = round(amount * 127)

            if sent.get(controller) != value:
                sent[controller] = value
                output.send(mido.Message("control_change", control=controller, value=value))


def play(note):
    global playing

    if note != playing:
        if playing is not None:
            output.send(mido.Message("note_off", note=playing))
        if note is not None:
            output.send(mido.Message("note_on", note=note, velocity=100))
        playing = note


dispatcher = Dispatcher()

for address in {control[0] for control in CONTROLS}:
    dispatcher.map(address, send_controls)

# The mediapipe2osc format sends hands without gestures.
dispatcher.map("/left", lambda address, *values: send_controls("/hand/left/landmarks", *values))
dispatcher.map("/right", lambda address, *values: send_controls("/hand/right/landmarks", *values))

dispatcher.map("/hand/right/gesture", lambda address, gesture, score: play(NOTES.get(gesture)))
dispatcher.map("/hand/right/present", lambda address, present: None if present else play(None))

print(f"OSC port {options.port} to MIDI output {options.midi or 'WebcamPoseToOsc'}, Ctrl-C to stop", flush=True)

try:
    BlockingOSCUDPServer(("0.0.0.0", options.port), dispatcher).serve_forever()
except KeyboardInterrupt:
    play(None)
