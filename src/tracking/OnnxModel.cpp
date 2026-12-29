#include "OnnxModel.h"

#include <stdexcept>

namespace wpo
{

namespace
{
Ort::Env& environment()
{
    static Ort::Env env (ORT_LOGGING_LEVEL_WARNING, "WebcamPoseToOsc");
    return env;
}
}  // namespace

std::vector<OnnxModel::Port> OnnxModel::makePorts (const Ort::Session& session, bool isInput)
{
    Ort::AllocatorWithDefaultOptions allocator;
    std::vector<Port> ports;
    const auto count = isInput ? session.GetInputCount() : session.GetOutputCount();

    for (std::size_t i = 0; i < count; ++i)
    {
        Port port;
        port.name = isInput ? session.GetInputNameAllocated (i, allocator).get()
                            : session.GetOutputNameAllocated (i, allocator).get();

        const auto type = isInput ? session.GetInputTypeInfo (i) : session.GetOutputTypeInfo (i);
        const auto info = type.GetTensorTypeAndShapeInfo();

        if (info.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT)
            throw std::runtime_error ("Model tensor '" + port.name + "' is not float32");

        port.shape = info.GetShape();
        std::size_t size = 1;

        for (auto& dimension : port.shape)
        {
            if (dimension < 0)  // dynamic: only ever the batch size here
                dimension = 1;

            size *= static_cast<std::size_t> (dimension);
        }

        port.data.resize (size);
        ports.push_back (std::move (port));
    }

    return ports;
}

OnnxModel::OnnxModel (std::span<const std::byte> modelBytes, int numThreads)
{
    Ort::SessionOptions options;
    options.SetIntraOpNumThreads (numThreads);
    options.SetInterOpNumThreads (1);
    options.SetGraphOptimizationLevel (GraphOptimizationLevel::ORT_ENABLE_ALL);
    // Don't burn CPU between camera frames.
    options.AddConfigEntry ("session.intra_op.allow_spinning", "0");

    session = Ort::Session (environment(), modelBytes.data(), modelBytes.size(), options);
    inputs = makePorts (session, true);
    outputs = makePorts (session, false);

    const auto memory = Ort::MemoryInfo::CreateCpu (OrtArenaAllocator, OrtMemTypeDefault);
    const auto bind = [&memory] (std::vector<Port>& ports, auto& names, auto& values)
    {
        for (auto& port : ports)
        {
            names.push_back (port.name.c_str());
            values.push_back (Ort::Value::CreateTensor<float> (
                memory, port.data.data(), port.data.size(), port.shape.data(), port.shape.size()));
        }
    };
    bind (inputs, inputNames, inputValues);
    bind (outputs, outputNames, outputValues);
}

void OnnxModel::run()
{
    session.Run (Ort::RunOptions { nullptr },
                 inputNames.data(), inputValues.data(), inputValues.size(),
                 outputNames.data(), outputValues.data(), outputValues.size());
}

void checkTensorSize (std::span<const float> tensor, std::size_t expected)
{
    if (tensor.size() != expected)
        throw std::runtime_error ("Unexpected tensor size in a tracking model");
}

}  // namespace wpo
