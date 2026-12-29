#!/usr/bin/env python3
"""Downloads Google's MediaPipe models and converts them from TensorFlow Lite to ONNX.

    python3 -m venv venv
    venv/bin/pip install -r scripts/requirements.txt
    venv/bin/python scripts/convert_models.py build/converted-models

Every converted model is compared with the original on the same inputs, and the
script fails if any of them differ. It prints the SHA256 of each file; these change
from run to run, because tf2onnx names things inside the files differently each time.
"""

import argparse
import concurrent.futures
import hashlib
import io
import os
import ssl
import subprocess
import sys
import tempfile
import urllib.request
import warnings
import zipfile
from pathlib import Path

os.environ.setdefault("TF_CPP_MIN_LOG_LEVEL", "3")
warnings.filterwarnings("ignore", module="tensorflow")

BASE_URL = "https://storage.googleapis.com/mediapipe-models/"

# Bundle -> (SHA256, {model in the bundle: name of the ONNX file})
BUNDLES = {
    "gesture_recognizer/gesture_recognizer/float16/1/gesture_recognizer.task": (
        "97952348cf6a6a4915c2ea1496b4b37ebabc50cbbf80571435643c455f2b0482",
        {
            "hand_detector.tflite": "hand_detector.onnx",
            "hand_landmarks_detector.tflite": "hand_landmarks_detector.onnx",
            "gesture_embedder.tflite": "gesture_embedder.onnx",
            "canned_gesture_classifier.tflite": "canned_gesture_classifier.onnx",
        },
    ),
    "pose_landmarker/pose_landmarker_full/float16/1/pose_landmarker_full.task": (
        "5134a3aad27a58b93da0088d431f366da362b44e3ccfbe3462b3827a839011b1",
        {
            "pose_detector.tflite": "pose_detector.onnx",
            "pose_landmarks_detector.tflite": "pose_landmarks_detector.onnx",
        },
    ),
    "face_landmarker/face_landmarker/float16/1/face_landmarker.task": (
        "64184e229b263107bc2b804c6625db1341ff2bb731874b0bcc2fe6544e0bc9ff",
        {
            "face_detector.tflite": "face_detector.onnx",
            "face_landmarks_detector.tflite": "face_landmarks_detector.onnx",
            "face_blendshapes.tflite": "face_blendshapes.onnx",
        },
    ),
}

OPSET = 17
TEST_INPUT_RANGES = (1.0, 0.3, 0.05)  # random values from 0 to each of these
MAX_RELATIVE_ERROR = 1e-3  # largest difference allowed, relative to the output's largest value


def download(path, sha256):
    import certifi

    # Python from python.org has no certificates of its own on macOS.
    context = ssl.create_default_context(cafile=certifi.where())
    with urllib.request.urlopen(BASE_URL + path, timeout=60, context=context) as response:
        data = response.read()
    actual = hashlib.sha256(data).hexdigest()
    if actual != sha256:
        raise RuntimeError(f"{path} has SHA256 {actual}, expected {sha256}")
    return data


def find_models(bundle):
    """All .tflite files in a .task file, which is a zip that may hold further .task files."""
    models = {}
    with zipfile.ZipFile(io.BytesIO(bundle)) as archive:
        for name in archive.namelist():
            if name.endswith(".tflite"):
                models[name] = archive.read(name)
            elif name.endswith(".task"):
                models.update(find_models(archive.read(name)))
    return models


def make_interpreter(model, **options):
    import tensorflow as tf

    interpreter = tf.lite.Interpreter(model_content=model, **options)
    interpreter.allocate_tensors()
    return interpreter


def expand_sparse_weights(model):
    """Replaces compressed weights with plain ones, as tf2onnx has no DENSIFY operation."""
    import flatbuffers
    import numpy as np
    import tensorflow as tf
    from tensorflow.lite.python import schema_py_generated as schema

    tree = schema.ModelT.InitFromPackedBuf(model, 0)

    def is_densify(operator):
        code = tree.operatorCodes[operator.opcodeIndex]
        return max(code.builtinCode, code.deprecatedBuiltinCode) == schema.BuiltinOperator.DENSIFY

    if not any(is_densify(op) for graph in tree.subgraphs for op in graph.operators):
        return model
    if len(tree.subgraphs) != 1:
        raise RuntimeError("Compressed weights are only supported in models with one graph")

    # Let TensorFlow Lite do the expanding: run it once and read the results. Without its
    # default accelerator, which would keep the expanded weights to itself.
    interpreter = make_interpreter(
        model,
        experimental_preserve_all_tensors=True,
        experimental_op_resolver_type=tf.lite.experimental.OpResolverType.BUILTIN_WITHOUT_DEFAULT_DELEGATES)
    for detail in interpreter.get_input_details():
        interpreter.set_tensor(detail["index"], np.zeros(detail["shape"], detail["dtype"]))
    interpreter.invoke()

    graph = tree.subgraphs[0]
    for operator in filter(is_densify, graph.operators):
        compressed, expanded = graph.tensors[operator.inputs[0]], graph.tensors[operator.outputs[0]]
        buffer = schema.BufferT()
        buffer.data = np.frombuffer(interpreter.get_tensor(operator.outputs[0]).tobytes(), np.uint8)
        compressed.buffer = expanded.buffer = len(tree.buffers)
        compressed.sparsity = None
        tree.buffers.append(buffer)
    graph.operators = [op for op in graph.operators if not is_densify(op)]

    builder = flatbuffers.Builder(len(model) * 2)
    builder.Finish(tree.Pack(builder), b"TFL3")
    return bytes(builder.Output())


def compare(original, converted):
    """The largest relative difference between the two models' outputs."""
    import numpy as np
    import onnxruntime

    interpreter = make_interpreter(original)
    session = onnxruntime.InferenceSession(str(converted), providers=["CPUExecutionProvider"])
    inputs, outputs = interpreter.get_input_details(), interpreter.get_output_details()
    if len(inputs) != len(session.get_inputs()) or len(outputs) != len(session.get_outputs()):
        raise RuntimeError("the number of inputs or outputs differs")

    random = np.random.default_rng(0)
    worst = 0.0
    for limit in TEST_INPUT_RANGES:
        feed = {}
        for detail, port in zip(inputs, session.get_inputs()):
            value = random.random(detail["shape"], np.float32) * np.float32(limit)
            interpreter.set_tensor(detail["index"], value)
            feed[port.name] = value
        interpreter.invoke()

        for detail, actual in zip(outputs, session.run(None, feed)):
            expected = interpreter.get_tensor(detail["index"])
            if expected.shape != actual.shape:
                raise RuntimeError(f"output shapes differ: {expected.shape} and {actual.shape}")
            if not (np.isfinite(expected).all() and np.isfinite(actual).all()):
                raise RuntimeError("an output is not finite")
            worst = max(worst, float(np.abs(expected - actual).max() / max(np.abs(expected).max(), 1e-3)))
    return worst


def convert(model, destination):
    with tempfile.TemporaryDirectory() as folder:
        source = Path(folder) / f"{destination.stem}.tflite"  # the name ends up in the ONNX file
        source.write_bytes(expand_sparse_weights(model))
        result = subprocess.run(
            [sys.executable, "-m", "tf2onnx.convert", "--tflite", source.name,
             "--output", str(destination.resolve()), "--opset", str(OPSET)],
            cwd=folder, capture_output=True, text=True)
    if result.returncode != 0:
        raise RuntimeError("tf2onnx failed:\n" + result.stderr[-2000:])

    error = compare(model, destination)
    if error > MAX_RELATIVE_ERROR:
        raise RuntimeError(f"outputs differ by {error:.2g}")
    return error


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("output", type=Path, help="folder for the ONNX files")
    output = parser.parse_args().output
    output.mkdir(parents=True, exist_ok=True)

    jobs = []
    for path, (sha256, names) in BUNDLES.items():
        print("Downloading", path.rsplit("/", 1)[-1], flush=True)
        models = find_models(download(path, sha256))
        jobs += [(models[source], output / name) for source, name in names.items()]

    failed = False
    with concurrent.futures.ProcessPoolExecutor(max_workers=3) as pool:
        futures = {pool.submit(convert, *job): job[1] for job in jobs}
        for future in concurrent.futures.as_completed(futures):
            destination = futures[future]
            try:
                error = future.result()
                sha = hashlib.sha256(destination.read_bytes()).hexdigest()
                print(f"ok      {destination.name}  {destination.stat().st_size} bytes  largest difference {error:.1e}  {sha}", flush=True)
            except Exception as problem:
                failed = True
                destination.unlink(missing_ok=True)
                print(f"FAILED  {destination.name}: {problem}", flush=True)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
