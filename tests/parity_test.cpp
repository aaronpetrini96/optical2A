#include <RTNeural/RTNeural.h>
#include <cmath>
#include <iostream>
#include <fstream>
#include <algorithm>

using ModelType = RTNeural::ModelT<float, 3, 1, RTNeural::GRULayerT<float, 3, 32>, RTNeural::DenseT<float, 32, 1>>;

nlohmann::json readJson(const std::string& path)
{
    std::ifstream file(path);
    return nlohmann::json::parse(file);
}

int main()
{
    const auto modelJson = readJson(REPO_ROOT "/models/compressor.json");
    ModelType model;
    RTNeural::torch_helpers::loadGRU<float>(modelJson, "gru.", model.get<0>());
    RTNeural::torch_helpers::loadDense<float>(modelJson, "output.", model.get<1>());
    model.reset();

    const auto parity = readJson(REPO_ROOT "/tests/data/parity.json");
    const auto& inputs = parity["inputs"];
    const auto& expected = parity["expected"];

    alignas(RTNEURAL_DEFAULT_ALIGNMENT) float frame[3];
    float maxError = 0.f;
    for (size_t n = 0; n < inputs.size(); ++n)
    {
        for (size_t ch = 0; ch < 3; ++ch)
            frame[ch] = inputs[n][ch].get<float>();

        const float output = model.forward(frame);
        maxError = std::max(maxError, std::abs(output - expected[n].get<float>()));
    }

    std::cout << maxError << std::endl;
    return maxError < 1e-4f ? 0 : 1;
}