#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include <onnxruntime_cxx_api.h>

namespace wpo
{

/** An ONNX model with float inputs and outputs of fixed size. The buffers are
    allocated once: fill the inputs, call run(), read the outputs. */
class OnnxModel
{
public:
    /** Throws if the model cannot be loaded. */
    OnnxModel (std::span<const std::byte> modelBytes, int numThreads);

    std::span<float> input (std::size_t index) { return inputs.at (index).data; }
    std::span<const float> output (std::size_t index) const { return outputs.at (index).data; }

    void run();

private:
    struct Port
    {
        std::string name;
        std::vector<std::int64_t> shape;
        std::vector<float> data;
    };

    static std::vector<Port> makePorts (const Ort::Session&, bool isInput);

    Ort::Session session { nullptr };
    std::vector<Port> inputs, outputs;
    std::vector<const char*> inputNames, outputNames;
    std::vector<Ort::Value> inputValues, outputValues;
};

/** Throws if a model is not the one its tracker was written for. */
void checkTensorSize (std::span<const float> tensor, std::size_t expected);

}  // namespace wpo
