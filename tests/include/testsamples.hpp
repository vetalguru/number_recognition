// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef TESTS_INCLUDE_TESTSAMPLES_HPP_
#define TESTS_INCLUDE_TESTSAMPLES_HPP_

#include <algorithm>
#include <cstddef>
#include <vector>

#include "include/network.hpp"
#include "include/samples.hpp"

struct TestSamples {
    std::vector<std::vector<double>> inputs;
    std::vector<std::vector<double>> targets;

    // This object must outlive the result
    Samples samples() const {
        Samples result;
        result.count = inputs.size();
        result.inputSize = inputs.front().size();
        result.targetSize = targets.front().size();
        result.read = [this](std::size_t aIndex, float* aInput,
                             float* aTarget) {
            const auto toFloat = [](double aValue) {
                return static_cast<float>(aValue);
            };
            std::transform(inputs[aIndex].begin(), inputs[aIndex].end(),
                           aInput, toFloat);
            std::transform(targets[aIndex].begin(), targets[aIndex].end(),
                           aTarget, toFloat);
        };
        return result;
    }
};

inline TestSamples xorSamples() {
    return {{{0, 0}, {0, 1}, {1, 0}, {1, 1}},
            {{1, 0}, {0, 1}, {0, 1}, {1, 0}}};
}

// Enough data to make a network with large layers use its threads
inline TestSamples manySamples() {
    constexpr std::size_t kCount = 70;
    constexpr std::size_t kInputs = 50;
    TestSamples result;
    for (std::size_t i = 0; i < kCount; ++i) {
        std::vector<double> input(kInputs);
        for (std::size_t j = 0; j < kInputs; ++j) {
            input[j] = static_cast<double>((i * 7 + j * j) % 11) / 10.0;
        }
        std::vector<double> target(3, 0.0);
        target[i % 3] = 1.0;
        result.inputs.push_back(input);
        result.targets.push_back(target);
    }
    return result;
}

inline NetworkConfig networkFor(const TestSamples& aSamples,
                                const std::vector<LayerConfig>& aHidden) {
    NetworkConfig result;
    result.inputs = aSamples.inputs.front().size();
    result.hidden = aHidden;
    result.outputs = aSamples.targets.front().size();
    return result;
}

inline std::vector<float> parameters(const Network& aNetwork) {
    std::vector<float> result;
    for (const DenseLayer& layer : aNetwork.layers()) {
        result.insert(result.end(), layer.weights().begin(),
                      layer.weights().end());
        result.insert(result.end(), layer.biases().begin(),
                      layer.biases().end());
    }
    return result;
}

#endif  // TESTS_INCLUDE_TESTSAMPLES_HPP_
