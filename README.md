# WebcamPoseToOsc

![The app tracking both hands, the body and the face of someone at a webcam](docs/images/demo.gif)

Tracks your hands, body and face with a webcam and sends the landmarks as [Open Sound Control](https://en.wikipedia.org/wiki/Open_Sound_Control) (OSC), for Max/MSP, Pure Data, Python, Processing and anything else that speaks OSC. Each can be switched on or off while it runs.

It is the successor to [mediapipe2osc](https://github.com/tommymitch/mediapipe2osc) and can send the same messages. It is a [JUCE](https://juce.com) app that runs Google's MediaPipe models on [ONNX Runtime](https://onnxruntime.ai). Video never leaves the computer.

## Build

You need CMake 3.22 or newer and Xcode (macOS 13.4 or later) or Visual Studio 2022 (Windows, 64-bit). The first configure downloads JUCE, ONNX Runtime and the models.

```sh
cmake --preset release
cmake --build --preset release
open build/release/app/WebcamPoseToOsc_artefacts/Release/WebcamPoseToOsc.app
```

Start the app with `open` or a double-click. Started from a terminal or an IDE, macOS asks for camera permission for that program instead.

The Windows build has not been tested yet.

## Controls

| Control | What it does |
|---|---|
| *Camera* | chooses the webcam |
| *Hands*, *Body*, *Face* | switch each kind of tracking on or off; each one that is on uses more of the processor |
| *Max hands* | the most hands to look for |
| *Mirror* | flips the picture and `x`, like a mirror |
| *Send to*, *Port* | where the OSC messages go |
| *Format* | which [messages](#osc-dictionary) are sent |
| *Choose what to send...* | opens a list for picking [single points and expressions](#choosing-what-is-sent) |
| *Smoothing* | steadies the landmarks; turn it down for the quickest response |

In the picture, nearer landmarks are drawn larger and more solid.

## OSC dictionary

Messages go to `127.0.0.1` port `8000` over UDP unless you change it. `left` and `right` are your own left and right.

### Standard format

These are sent for every tracked camera frame, unless you [choose otherwise](#choosing-what-is-sent). Hands, body and face are sent separately, each as soon as it is ready.

| Address | Arguments |
|---|---|
| `/hand/left/present`, `/hand/right/present` | int: 1 if the hand is visible, otherwise 0 |
| `/hand/left/landmarks`, `/hand/right/landmarks` | 63 floats: x, y, z of [21 landmarks](#hand) |
| `/hand/left/gesture`, `/hand/right/gesture` | string: the gesture, float: its score from 0 to 1 |
| `/body/present` | int: 1 if a person is visible, otherwise 0 |
| `/body/landmarks` | 99 floats: x, y, z of [33 landmarks](#body) |
| `/body/visibility` | 33 floats: how likely each landmark is to be in view, from 0 to 1 |
| `/face/present` | int: 1 if a face is visible, otherwise 0 |
| `/face/landmarks` | 1434 floats: x, y, z of [478 landmarks](#face) |
| `/face/expressions` | 52 floats from 0 to 1, in [this order](#face-expressions) |

Everything but `present` is only sent for what is visible. There is at most one hand per side, one body and one face. The gestures are `None`, `Closed_Fist`, `Open_Palm`, `Pointing_Up`, `Thumb_Down`, `Thumb_Up`, `Victory` and `ILoveYou`.

### Choosing what is sent

*Choose what to send...* opens a searchable list. Untick what you don't need, and tick single points or expressions to get each one in a message of its own. The app remembers your choice.

| Address | Arguments |
|---|---|
| `/hand/left/wrist`, `/hand/right/wrist` | x, y, z |
| `/hand/right/index/tip` and so on | x, y, z of one joint: `left` or `right`, then `thumb`, `index`, `middle`, `ring` or `pinky`, then the joint |
| `/body/nose` | x, y, z |
| `/body/left/wrist` and so on | x, y, z: `left` or `right`, then `eye_inner`, `eye`, `eye_outer`, `ear`, `mouth`, `shoulder`, `elbow`, `wrist`, `pinky`, `index`, `thumb`, `hip`, `knee`, `ankle`, `heel` or `toes` |
| `/face/forehead`, `/face/nose`, `/face/chin`, `/face/lip/upper`, `/face/lip/lower`, `/face/left/mouth`, `/face/right/mouth`, `/face/left/iris`, `/face/right/iris`, `/face/left/eye_inner`, `/face/left/eye_outer`, `/face/right/eye_inner`, `/face/right/eye_outer` | x, y, z |
| `/face/expression/mouthSmileLeft` and so on | float from 0 to 1, for any [expression](#face-expressions) but `_neutral` |

The joints of a finger are `mcp`, `pip`, `dip` and `tip`, from the knuckle to the tip. Those of the thumb are `cmc`, `mcp`, `ip` and `tip`.

Like the other messages, these are only sent for what is visible.

### mediapipe2osc format

`/left` and `/right`, each with the same 63 floats, and nothing when no hand is visible. What you choose to send does not affect hands in this format. Body and face, which mediapipe2osc did not have, are sent as in the standard format. Patches made for mediapipe2osc should work unchanged; for the closest match, leave *Mirror* on and turn *Smoothing* down to zero.

### Reading the landmarks

Each `landmarks` message is one flat list: `x`, `y`, `z` of landmark 0, then `x`, `y`, `z` of landmark 1, and so on. Counting arguments from 0, landmark *n* starts at argument 3 × *n*. The tip of the index finger is hand landmark 8, for example, so it is arguments 24, 25 and 26.

- `x` and `y` run from 0 to 1 across the camera image, from the top left. They can go a little outside that range at the edges. *Mirror* flips `x`.
- `z` is an estimate of depth, on roughly the same scale as `x`. Negative is closer to the camera. It is relative to the wrist for a hand, the middle of the hips for the body and the middle of the head for the face.

This prints the tip of the right index finger, using [python-osc](https://pypi.org/project/python-osc/):

```python
from pythonosc.dispatcher import Dispatcher
from pythonosc.osc_server import BlockingOSCUDPServer

INDEX_FINGER_TIP = 8

def hand(address, *values):
    x, y, z = values[3 * INDEX_FINGER_TIP:][:3]
    print(f"x {x:.2f}  y {y:.2f}  z {z:.2f}")

dispatcher = Dispatcher()
dispatcher.map("/hand/right/landmarks", hand)
BlockingOSCUDPServer(("127.0.0.1", 8000), dispatcher).serve_forever()
```

There are more [examples](examples) for Max, Pure Data, SuperCollider, Processing and Python, including a MIDI bridge and a way to record and replay a performance.

## Landmark numbers

### Hand

21 landmarks, in `/hand/left/landmarks` and `/hand/right/landmarks`, and in `/left` and `/right`. Both hands use the same numbers.

![Numbered hand landmarks](docs/images/hand-landmarks.png)

### Body

33 landmarks, in `/body/landmarks`. `/body/visibility` has one value for each, in the same order. Tracking needs most of the body in view.

![Numbered body landmarks](docs/images/body-landmarks.png)

### Face

478 landmarks, in `/face/landmarks`. Some useful ones:

| Landmark | Number |
|---|---|
| Top of the forehead | 10 |
| Tip of the nose | 4 |
| Bottom of the chin | 152 |
| Corners of the right eye, outer and inner | 33, 133 |
| Corners of the left eye, outer and inner | 263, 362 |
| Centre of the right and left iris | 468, 473 |
| Corners of the mouth, right and left | 61, 291 |
| Inner edge of the upper and lower lip | 13, 14 |

The face is drawn partly flattened out and seen from the front, so its right side is on the left. The dashed areas have close-ups below.

![Numbered face landmarks](docs/images/face-overview.svg)

![Right eye landmarks](docs/images/face-right-eye.svg)

![Left eye landmarks](docs/images/face-left-eye.svg)

![Nose landmarks](docs/images/face-nose.svg)

![Lips landmarks](docs/images/face-lips.svg)

The message is about 7 KB, so some programs may need their UDP receive size raised for it.

### Face expressions

52 values, in `/face/expressions`. Left and right are the person's own. `_neutral` can be ignored.

| | | | |
|---|---|---|---|
| 0 `_neutral` | 13 `eyeLookInLeft` | 26 `jawRight` | 39 `mouthRight` |
| 1 `browDownLeft` | 14 `eyeLookInRight` | 27 `mouthClose` | 40 `mouthRollLower` |
| 2 `browDownRight` | 15 `eyeLookOutLeft` | 28 `mouthDimpleLeft` | 41 `mouthRollUpper` |
| 3 `browInnerUp` | 16 `eyeLookOutRight` | 29 `mouthDimpleRight` | 42 `mouthShrugLower` |
| 4 `browOuterUpLeft` | 17 `eyeLookUpLeft` | 30 `mouthFrownLeft` | 43 `mouthShrugUpper` |
| 5 `browOuterUpRight` | 18 `eyeLookUpRight` | 31 `mouthFrownRight` | 44 `mouthSmileLeft` |
| 6 `cheekPuff` | 19 `eyeSquintLeft` | 32 `mouthFunnel` | 45 `mouthSmileRight` |
| 7 `cheekSquintLeft` | 20 `eyeSquintRight` | 33 `mouthLeft` | 46 `mouthStretchLeft` |
| 8 `cheekSquintRight` | 21 `eyeWideLeft` | 34 `mouthLowerDownLeft` | 47 `mouthStretchRight` |
| 9 `eyeBlinkLeft` | 22 `eyeWideRight` | 35 `mouthLowerDownRight` | 48 `mouthUpperUpLeft` |
| 10 `eyeBlinkRight` | 23 `jawForward` | 36 `mouthPressLeft` | 49 `mouthUpperUpRight` |
| 11 `eyeLookDownLeft` | 24 `jawLeft` | 37 `mouthPressRight` | 50 `noseSneerLeft` |
| 12 `eyeLookDownRight` | 25 `jawOpen` | 38 `mouthPucker` | 51 `noseSneerRight` |

## Using it in another app

| Target | Contains | Needs |
|---|---|---|
| `wpo_tracking` | the trackers and the thread they run on | ONNX Runtime |
| `wpo_camera` | webcam input | `wpo_tracking`, JUCE |
| `wpo_osc` | OSC output | `wpo_tracking`, JUCE |
| `wpo_models` | the model files, compiled in, and functions that make trackers with them | `wpo_tracking`, JUCE's CMake support |

Add this repository with `add_subdirectory` and link the ones you need; [`app/`](app) shows how they fit together. To add another tracking model, implement [`Tracker`](src/tracking/Tracker.h).

## Tests

```sh
ctest --preset release
```

To see what is tracked in a photo:

```sh
build/release/tests/wpo_tests_artefacts/Release/wpo_tests photo.jpg
```

## Converting the models

The build downloads converted models from [mediapipe-onnx-models](https://github.com/tommymitch/mediapipe-onnx-models), so you only need this to update them or add more. [`scripts/convert_models.py`](scripts/convert_models.py) downloads Google's hand, body and face models, converts them to ONNX and checks every result against the original. It needs Python, which building the app does not:

```sh
python3 -m venv venv
venv/bin/pip install -r scripts/requirements.txt
venv/bin/python scripts/convert_models.py build/converted-models
```

## Redrawing the face diagrams

[`scripts/draw_face_landmarks.py`](scripts/draw_face_landmarks.py) draws them from MediaPipe's face mesh. How to run it is at the top of the file.

## Credits

Developed by [Tom Mitchell](https://go.uwe.ac.uk/tom) ([@teamaxe](https://twitter.com/teamaxe)) at [mica lab](https://micalab.org).

This work was supported by UK Research and Innovation [grant number MR/X036103/1], through the [Future Leaders Fellowship](https://www.uwe.ac.uk/news/professor-tom-mitchell-awarded-future-leaders-fellowship) *Sensing Music Interactions from the Outside-In: Accessible Innovation Fusing Wearable Technology and Physical Prototyping*. Read more about the project, [Outside Interactions](https://micalab.org/projects/outside-in/).

With further support from:

- [Bristol+Bath Creative R+D (AHRC)](https://bristolbathcreative.org/), through a fellowship in [Expanded Performance](https://bristolbathcreative.org/activities/expanded-performance) that led to mediapipe2osc: [read the article](https://bristolbathcreative.org/article/mediapipe-to-osc-camera-based-motion-tracking-for-expanded-performance)
- [University of the West of England](https://uwe.ac.uk)
- [MiMU Gloves Ltd](https://mimugloves.com/)

<p><a href="https://micalab.org"><img src="docs/images/logos/mica-lab.png" alt="mica lab" height="34"/></a> &nbsp; <a href="https://www.ukri.org"><img src="docs/images/logos/ukri.png" alt="UK Research and Innovation" height="34"/></a> &nbsp; <a href="https://uwe.ac.uk"><img src="docs/images/logos/uwe.png" alt="UWE Bristol" height="34"/></a> &nbsp; <a href="https://bristolbathcreative.org/article/mediapipe-to-osc-camera-based-motion-tracking-for-expanded-performance"><img src="docs/images/logos/bbcrd.png" alt="Bristol+Bath Creative R+D" height="34"/></a></p>

<p><a href="https://mimugloves.com/"><img src="docs/images/logos/mimu.png" alt="MiMU Gloves" height="34"/></a> &nbsp; <a href="https://www.uwe.ac.uk/research/centres-and-groups/ct-lab"><img src="docs/images/logos/ctl.png" alt="Creative Technologies Lab" height="34"/></a> &nbsp; <a href="https://github.com/google-ai-edge/mediapipe"><img src="docs/images/logos/mediapipe.png" alt="MediaPipe" height="34"/></a></p>

It builds on Google's [MediaPipe](https://github.com/google-ai-edge/mediapipe) and on the [Real-Time Neural Inference Workshop](https://github.com/anira-project/realtime-inference-workshop) by the anira project.

## Licence

[Apache 2.0](LICENSE). The code and models it builds on have their own licences, listed in [THIRD_PARTY.md](THIRD_PARTY.md). JUCE in particular is available under the AGPLv3 or a commercial licence, so a closed-source app needs the latter.
