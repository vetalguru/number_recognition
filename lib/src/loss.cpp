// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include "include/loss.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "include/activation.hpp"

namespace {
// Softmax: the answers are probabilities that add up to 1
class CrossEntropy final : public Loss {
 public:
    const char* name() const noexcept override {
        return "cross-entropy";
    }

    void toAnswer(float* aValues, std::size_t aSize) const noexcept override {
        const float largest = *std::max_element(aValues, aValues + aSize);
        float sum = 0.0F;
        for (std::size_t i = 0; i < aSize; ++i) {
            aValues[i] = std::exp(aValues[i] - largest);
            sum += aValues[i];
        }
        for (std::size_t i = 0; i < aSize; ++i) {
            aValues[i] /= sum;
        }
    }

    double compute(const float* aAnswer, const float* aTarget, float* aDeltas,
                   std::size_t aSize) const noexcept override {
        constexpr float kSmallest = 1e-30F;
        double loss = 0.0;
        for (std::size_t i = 0; i < aSize; ++i) {
            aDeltas[i] = aTarget[i] - aAnswer[i];
            if (aTarget[i] > 0.0F) {
                // Not std::max: it would hide NaN
                const double answer =
                    aAnswer[i] < kSmallest ? kSmallest : aAnswer[i];
                loss -= static_cast<double>(aTarget[i]) * std::log(answer);
            }
        }
        return loss;
    }
};

// Logistic sigmoid: each answer is a number from 0 to 1 on its own
class SquaredError final : public Loss {
 public:
    const char* name() const noexcept override {
        return "squared-error";
    }

    void toAnswer(float* aValues, std::size_t aSize) const noexcept override {
        m_logistic->apply(aValues, aSize);
    }

    double compute(const float* aAnswer, const float* aTarget, float* aDeltas,
                   std::size_t aSize) const noexcept override {
        double loss = 0.0;
        for (std::size_t i = 0; i < aSize; ++i) {
            const float error = aTarget[i] - aAnswer[i];
            aDeltas[i] = error;
            loss += 0.5 * static_cast<double>(error) * error;
        }
        m_logistic->multiplyByDerivative(aAnswer, aDeltas, aSize);
        return loss;
    }

 private:
    const Activation* m_logistic = &findActivation("logistic");
};

const std::array<const Loss*, 2>& allLosses() {
    static const CrossEntropy crossEntropy;
    static const SquaredError squaredError;
    static const std::array<const Loss*, 2> all{&crossEntropy, &squaredError};
    return all;
}
}  // namespace

const Loss& findLoss(const std::string& aName) {
    for (const Loss* loss : allLosses()) {
        if (aName == loss->name()) {
            return *loss;
        }
    }
    throw std::invalid_argument("Unknown loss \"" + aName + "\"");
}

std::vector<std::string> lossNames() {
    std::vector<std::string> result;
    result.reserve(allLosses().size());
    for (const Loss* loss : allLosses()) {
        result.emplace_back(loss->name());
    }
    return result;
}
