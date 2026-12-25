// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef TESTS_INCLUDE_REFERENCE_HPP_
#define TESTS_INCLUDE_REFERENCE_HPP_

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "include/network.hpp"

// The same network written in the simplest way and in double precision. The
// tests compare the fast code with it.
namespace reference {

using Matrix = std::vector<std::vector<double>>;

inline double activate(const std::string& aName, double x) {
    static const std::map<std::string, std::function<double(double)>> all{
        {"relu", [](double v) { return v > 0 ? v : 0.0; }},
        {"logistic", [](double v) { return 1 / (1 + std::exp(-v)); }},
        {"tanh", [](double v) { return std::tanh(v); }},
        {"softsign", [](double v) { return v / (1 + std::fabs(v)); }},
        {"hard-sigmoid",
            [](double v) { return std::clamp(v / 6 + 0.5, 0.0, 1.0); }}};
    return all.at(aName)(x);
}

struct Layer {
    Matrix weights;  // Row N is for neuron N
    std::vector<double> biases;
};

inline std::vector<Layer> layersOf(const Network& aNetwork) {
    std::vector<Layer> result;
    for (const DenseLayer& layer : aNetwork.layers()) {
        Layer& copy = result.emplace_back();
        copy.biases.assign(layer.biases().begin(), layer.biases().end());
        for (std::size_t i = 0; i < layer.outputs(); ++i) {
            const float* row = layer.weights().data() + i * layer.inputs();
            copy.weights.emplace_back(row, row + layer.inputs());
        }
    }
    return result;
}

inline std::vector<double> predict(const NetworkConfig& aConfig,
                                   const std::vector<Layer>& aLayers,
                                   std::vector<double> aValues) {
    for (std::size_t i = 0; i < aLayers.size(); ++i) {
        std::vector<double> next = aLayers[i].biases;
        for (std::size_t j = 0; j < next.size(); ++j) {
            for (std::size_t k = 0; k < aValues.size(); ++k) {
                next[j] += aLayers[i].weights[j][k] * aValues[k];
            }
            if (i < aConfig.hidden.size()) {
                next[j] = activate(aConfig.hidden[i].activation, next[j]);
            }
        }
        aValues = next;
    }

    double sum = 0.0;
    for (double& value : aValues) {
        value = aConfig.loss == "cross-entropy" ? std::exp(value)
                                                : activate("logistic", value);
        sum += value;
    }
    if (aConfig.loss == "cross-entropy") {
        for (double& value : aValues) {
            value /= sum;
        }
    }
    return aValues;
}

// The average loss of the samples
inline double loss(const NetworkConfig& aConfig,
                   const std::vector<Layer>& aLayers, const Matrix& aInputs,
                   const Matrix& aTargets) {
    double result = 0.0;
    for (std::size_t i = 0; i < aInputs.size(); ++i) {
        const auto answer = predict(aConfig, aLayers, aInputs[i]);
        for (std::size_t j = 0; j < answer.size(); ++j) {
            const double target = aTargets[i][j];
            result += aConfig.loss == "cross-entropy"
                ? -target * std::log(answer[j])
                : 0.5 * (target - answer[j]) * (target - answer[j]);
        }
    }
    return result / static_cast<double>(aInputs.size());
}

}  // namespace reference

#endif  // TESTS_INCLUDE_REFERENCE_HPP_
