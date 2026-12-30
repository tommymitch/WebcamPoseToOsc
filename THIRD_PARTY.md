# Third-party software and models

| Component | Used for | Licence |
|---|---|---|
| [JUCE](https://github.com/juce-framework/JUCE) 9.0.5 | app, OSC, Windows camera | AGPLv3 or [commercial](https://juce.com/legal/juce-9-licence/) |
| [ONNX Runtime](https://github.com/microsoft/onnxruntime) 1.26.0 | running the models | [MIT](https://github.com/microsoft/onnxruntime/blob/v1.26.0/LICENSE), with its own [third-party notices](https://github.com/microsoft/onnxruntime/blob/v1.26.0/ThirdPartyNotices.txt) |
| [MediaPipe](https://github.com/google-ai-edge/mediapipe) models, converted to ONNX, and tracking steps that follow its source | tracking | Apache 2.0 |
| [Real-Time Neural Inference Workshop](https://github.com/anira-project/realtime-inference-workshop), by the anira project | parts of the tracking and camera code | Apache 2.0 |
| [Questrial](https://github.com/googlefonts/questrial) | the font in the app | [SIL Open Font Licence 1.1](app/fonts/OFL.txt) |

## Models

The models are by Google, converted from TensorFlow Lite to ONNX and downloaded from [mediapipe-onnx-models](https://github.com/tommymitch/mediapipe-onnx-models). Checked on 29 December 2026:

| Models | Licence | Source |
|---|---|---|
| Hand detector and landmarks | Apache 2.0 | [model card](https://storage.googleapis.com/mediapipe-assets/Model%20Card%20Hand%20Tracking%20(Lite_Full)%20with%20Fairness%20Oct%202021.pdf) |
| Gesture embedder and classifier | Apache 2.0, by Google's general statement | the [model card](https://storage.googleapis.com/mediapipe-assets/gesture_recognizer/model_card_hand_gesture_classification_with_faireness_2022.pdf) names no licence; a MediaPipe collaborator says models are Apache 2.0 unless otherwise noted ([issue 6355](https://github.com/google-ai-edge/mediapipe/issues/6355)) |
| Body detector and landmarks | Apache 2.0 | [model card](https://storage.googleapis.com/mediapipe-assets/Model%20Card%20BlazePose%20GHUM%203D.pdf) |
| Face detector | Apache 2.0 | [model card](https://storage.googleapis.com/mediapipe-assets/MediaPipe%20BlazeFace%20Model%20Card%20(Short%20Range).pdf) |
| Face landmarks | Apache 2.0 | [model card](https://storage.googleapis.com/mediapipe-assets/Model%20Card%20MediaPipe%20Face%20Mesh%20V2.pdf) |
| Face expressions | Apache 2.0 | [model card](https://storage.googleapis.com/mediapipe-assets/Model%20Card%20Blendshape%20V2.pdf) |

The model cards also describe the intended uses. The models are not meant for life-critical decisions, and the gesture card rules out surveillance and identity recognition.

## Notes

Files adapted from the workshop say so at the top, with what was changed.

The hand and body landmark diagrams in `docs/images` are from MediaPipe's documentation, placed on a white background. The face diagrams are drawn from MediaPipe's face mesh. Both are Apache 2.0.

The logos in `docs/images/logos` and `app/images` belong to their owners and are not covered by this repository's licence.

The static ONNX Runtime library is built by the [anira project](https://github.com/anira-project/backends). Neither the anira library nor any of its other dependencies is used.

An app that includes this code must ship the licence texts of the components it contains.
