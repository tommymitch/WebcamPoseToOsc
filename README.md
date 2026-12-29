# WebcamPoseToOsc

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

## OSC messages

Messages go to `127.0.0.1` port `8000` unless you change it. `left` and `right` are your own left and right hands.

### Standard format

Sent for every tracked camera frame. Hands, body and face are sent separately, each as soon as it is ready.

| Address | Arguments |
|---|---|
| `/hand/left/present`, `/hand/right/present` | int: 1 if the hand is visible, otherwise 0 |
| `/hand/left/landmarks`, `/hand/right/landmarks` | 63 floats: x, y, z of 21 landmarks |
| `/hand/left/gesture`, `/hand/right/gesture` | string: the gesture, float: its score from 0 to 1 |
| `/body/present` | int: 1 if a person is visible, otherwise 0 |
| `/body/landmarks` | 99 floats: x, y, z of 33 landmarks |
| `/body/visibility` | 33 floats: how likely each landmark is to be in view, from 0 to 1 |
| `/face/present` | int: 1 if a face is visible, otherwise 0 |
| `/face/landmarks` | 1434 floats: x, y, z of 478 landmarks |
| `/face/expressions` | 52 floats from 0 to 1, in the order [below](#face-expressions) |

Everything but `present` is only sent for what is visible. There is at most one hand per side, one body and one face. The gestures are `None`, `Closed_Fist`, `Open_Palm`, `Pointing_Up`, `Thumb_Down`, `Thumb_Up`, `Victory` and `ILoveYou`.

### mediapipe2osc format

`/left` and `/right`, each with the same 63 floats, and nothing when no hand is visible. Body and face, which mediapipe2osc did not have, are sent as in the standard format. Patches made for mediapipe2osc should work unchanged; for the closest match, leave *Mirror* on and turn *Smoothing* down to zero.

### Landmarks

- `x` and `y` run from 0 to 1 across the camera image, from the top left. They can go a little outside that range at the edges. *Mirror* flips `x`.
- `z` is an estimate of depth relative to the wrist, the middle of the hips or the middle of the head, on roughly the same scale as `x`. Negative is closer to the camera.
- The order is MediaPipe's, for the [body](https://ai.google.dev/edge/mediapipe/solutions/vision/pose_landmarker#pose_landmarker_model) and the [face](https://storage.googleapis.com/mediapipe-assets/documentation/mediapipe_face_landmark_fullsize.png) too. For a hand, 0 is the wrist, then four points each, from base to tip, for the thumb (1-4), index (5-8), middle (9-12), ring (13-16) and little finger (17-20).

Body tracking needs most of the body in view. `/face/landmarks` is a large message of about 7 KB, so some programs may need their UDP receive size raised for it.

### Face expressions

Left and right are the person's own. The first value, `_neutral`, can be ignored.

0 `_neutral`, 1 `browDownLeft`, 2 `browDownRight`, 3 `browInnerUp`, 4 `browOuterUpLeft`, 5 `browOuterUpRight`, 6 `cheekPuff`, 7 `cheekSquintLeft`, 8 `cheekSquintRight`, 9 `eyeBlinkLeft`, 10 `eyeBlinkRight`, 11 `eyeLookDownLeft`, 12 `eyeLookDownRight`, 13 `eyeLookInLeft`, 14 `eyeLookInRight`, 15 `eyeLookOutLeft`, 16 `eyeLookOutRight`, 17 `eyeLookUpLeft`, 18 `eyeLookUpRight`, 19 `eyeSquintLeft`, 20 `eyeSquintRight`, 21 `eyeWideLeft`, 22 `eyeWideRight`, 23 `jawForward`, 24 `jawLeft`, 25 `jawOpen`, 26 `jawRight`, 27 `mouthClose`, 28 `mouthDimpleLeft`, 29 `mouthDimpleRight`, 30 `mouthFrownLeft`, 31 `mouthFrownRight`, 32 `mouthFunnel`, 33 `mouthLeft`, 34 `mouthLowerDownLeft`, 35 `mouthLowerDownRight`, 36 `mouthPressLeft`, 37 `mouthPressRight`, 38 `mouthPucker`, 39 `mouthRight`, 40 `mouthRollLower`, 41 `mouthRollUpper`, 42 `mouthShrugLower`, 43 `mouthShrugUpper`, 44 `mouthSmileLeft`, 45 `mouthSmileRight`, 46 `mouthStretchLeft`, 47 `mouthStretchRight`, 48 `mouthUpperUpLeft`, 49 `mouthUpperUpRight`, 50 `noseSneerLeft`, 51 `noseSneerRight`.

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

## Licence

[Apache 2.0](LICENSE). The code and models it builds on have their own licences, listed in [THIRD_PARTY.md](THIRD_PARTY.md). JUCE in particular is available under the AGPLv3 or a commercial licence, so a closed-source app needs the latter.
