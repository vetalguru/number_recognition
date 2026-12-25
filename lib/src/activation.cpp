// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include "include/activation.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
// Makes a function from its name and two formulas for one value: value(x) and
// derivative(y), where y is value(x). The compiler puts them into the loops,
// so only one virtual call is made for many values.
template <typename Formula>
class ElementwiseActivation : public Activation {
 public:
    const char* name() const noexcept override {
        return Formula::kName;
    }

    double learningRate() const noexcept override {
        return Formula::kLearningRate;
    }

    void apply(float* aValues, std::size_t aSize) const noexcept override {
        std::transform(aValues, aValues + aSize, aValues, Formula::value);
    }

    void multiplyByDerivative(const float* aOutputs, float* aDeltas,
                              std::size_t aSize) const noexcept override {
        for (std::size_t i = 0; i < aSize; ++i) {
            aDeltas[i] *= Formula::derivative(aOutputs[i]);
        }
    }
};

struct Logistic {
    static constexpr char kName[] = "logistic";
    static constexpr double kLearningRate = 1.0;
    static float value(float x) noexcept {
        return 1.0F / (1.0F + std::exp(-x));
    }
    static float derivative(float y) noexcept {
        return y * (1.0F - y);
    }
};

struct Tanh {
    static constexpr char kName[] = "tanh";
    static constexpr double kLearningRate = 0.2;
    static float value(float x) noexcept {
        return std::tanh(x);
    }
    static float derivative(float y) noexcept {
        return 1.0F - y * y;
    }
};

struct Softsign {
    static constexpr char kName[] = "softsign";
    static constexpr double kLearningRate = 0.4;
    static float value(float x) noexcept {
        return x / (1.0F + std::fabs(x));
    }
    static float derivative(float y) noexcept {
        const float root = 1.0F - std::fabs(y);
        return root * root;
    }
};

// A straight line from 0 to 1 between -3 and 3
struct HardSigmoid {
    static constexpr char kName[] = "hard-sigmoid";
    static constexpr double kLearningRate = 1.0;
    static constexpr float kSlope = 1.0F / 6.0F;
    static float value(float x) noexcept {
        return std::min(1.0F, std::max(0.0F, x * kSlope + 0.5F));
    }
    static float derivative(float y) noexcept {
        return y > 0.0F && y < 1.0F ? kSlope : 0.0F;
    }
};

struct Relu {
    static constexpr char kName[] = "relu";
    static constexpr double kLearningRate = 0.1;
    static float value(float x) noexcept {
        return std::max(0.0F, x);
    }
    static float derivative(float y) noexcept {
        return y > 0.0F ? 1.0F : 0.0F;
    }
};

class ReluActivation final : public ElementwiseActivation<Relu> {
 public:
    // He initialization
    float weightLimit(std::size_t aInputs,
                      std::size_t /*aOutputs*/) const noexcept override {
        return std::sqrt(6.0F / static_cast<float>(aInputs));
    }
};

const std::array<const Activation*, 5>& allActivations() {
    static const ReluActivation relu;
    static const ElementwiseActivation<Logistic> logistic;
    static const ElementwiseActivation<Tanh> tanh;
    static const ElementwiseActivation<Softsign> softsign;
    static const ElementwiseActivation<HardSigmoid> hardSigmoid;
    static const std::array<const Activation*, 5> all{
        &relu, &logistic, &tanh, &softsign, &hardSigmoid};
    return all;
}
}  // namespace

// Glorot initialization
float Activation::weightLimit(std::size_t aInputs,
                              std::size_t aOutputs) const noexcept {
    return std::sqrt(6.0F / static_cast<float>(aInputs + aOutputs));
}

const Activation& findActivation(const std::string& aName) {
    const std::string name = aName == "sigmoid" ? Logistic::kName : aName;
    for (const Activation* activation : allActivations()) {
        if (name == activation->name()) {
            return *activation;
        }
    }
    throw std::invalid_argument("Unknown activation function \"" + aName +
                                "\"");
}

std::vector<std::string> activationNames() {
    std::vector<std::string> result;
    result.reserve(allActivations().size());
    for (const Activation* activation : allActivations()) {
        result.emplace_back(activation->name());
    }
    return result;
}
