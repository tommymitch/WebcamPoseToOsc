# Examples

Start WebcamPoseToOsc first. The examples work with its default settings: *Format* set to *Standard*, port 8000. Switch on *Body* and *Face* for the examples that use them.

Only one program can use a port at a time. To run two examples at once, or if nothing arrives because something else is using port 8000, change the port in both the app and the example.

## Max

Open [`max/WebcamPoseToOsc.maxpat`](max/WebcamPoseToOsc.maxpat). It draws the landmarks, and has four parts to copy from:

1. a theremin played with your right index fingertip
2. gestures of your right hand, as triggers
3. a smile and an open jaw, as values from 0 to 1
4. the position of your left wrist, from body tracking

Keep `draw_landmarks.js` in the same folder. The drawing also understands the mediapipe2osc format.

## Processing

[`processing/DrawLandmarks`](processing/DrawLandmarks) draws hands, body and face. It needs no libraries: copy the `Osc` tab into your own sketch to receive messages there.

## Python

```sh
cd examples/python
python3 -m venv venv
venv/bin/pip install -r requirements.txt
```

On Windows, use `venv\Scripts\python` and `venv\Scripts\pip`.

| Script | What it does |
|---|---|
| `venv/bin/python monitor.py` | shows every message as it arrives, with how often and its values. Start here if something isn't working |
| `venv/bin/python osc_to_midi.py` | turns fingertips, a smile and an open jaw into MIDI controllers, and gestures into notes, for Ableton Live and other music software |
| `venv/bin/python record_and_replay.py record take1.osc` | records a performance |
| `venv/bin/python record_and_replay.py play take1.osc --loop` | plays it back, without the app or a camera |

Recording and replaying is handy for building a patch without waving at the camera all day. Both need the port, so stop recording before opening your patch, and close the app before playing.

To map MIDI in Ableton Live, choose *WebcamPoseToOsc* as a MIDI input and switch on *Remote* for it in the settings. All the controllers move at once, so to map one of them, first leave only its line in `CONTROLS` at the top of the script.

## Older examples

[mediapipe2osc](https://github.com/tommymitch/mediapipe2osc/tree/HEAD/oscexamples) has a Max patch and a JUCE app that draw hands. They need *Format* set to *mediapipe2osc*.
