// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include "include/denselayer.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

#include "include/kernels.hpp"
#include "include/threadpool.hpp"

namespace {
// Four rows of a matrix that starts at aFirst
kernels::QuadPtr fourRows(const float* aFirst, std::size_t aRowSize) {
    return {aFirst, aFirst + aRowSize, aFirst + 2 * aRowSize,
            aFirst + 3 * aRowSize};
}
}  // namespace

DenseLayer::DenseLayer(std::size_t aInputs, std::size_t aOutputs)
    : m_inputs(aInputs)
    , m_outputs(aOutputs)
    , m_weights(aInputs * aOutputs, 0.0F)
    , m_biases(aOutputs, 0.0F) {
}

std::size_t DenseLayer::inputs() const noexcept {
    return m_inputs;
}

std::size_t DenseLayer::outputs() const noexcept {
    return m_outputs;
}

const std::vector<float>& DenseLayer::weights() const noexcept {
    return m_weights;
}

const std::vector<float>& DenseLayer::biases() const noexcept {
    return m_biases;
}

const float* DenseLayer::row(std::size_t aNeuron) const noexcept {
    return m_weights.data() + aNeuron * m_inputs;
}

void DenseLayer::setWeights(std::vector<float> aWeights,
                            std::vector<float> aBiases) {
    if (aWeights.size() != m_weights.size() ||
        aBiases.size() != m_biases.size()) {
        throw std::invalid_argument("Wrong number of weights in a layer");
    }
    m_weights = std::move(aWeights);
    m_biases = std::move(aBiases);
}

void DenseLayer::randomize(float aLimit, std::mt19937* aGenerator) {
    // The standard distributions give different numbers in different standard
    // libraries, std::mt19937 itself does not
    constexpr double kHalfRange = 2147483648.0;  // 2^31
    for (float& weight : m_weights) {
        const double number =
            static_cast<double>((*aGenerator)()) / kHalfRange - 1.0;
        weight = aLimit * static_cast<float>(number);
    }
    std::fill(m_biases.begin(), m_biases.end(), 0.0F);
}

void DenseLayer::computeSums(const float* aInputs, std::size_t aCount,
                             float* aSums, ThreadPool* aPool) const {
    aPool->parallelFor(m_outputs, aCount * m_weights.size(),
        [&](std::size_t aBegin, std::size_t aEnd) {
            for (std::size_t j = aBegin; j < aEnd; ++j) {
                std::size_t i = 0;
                for (; i + 4 <= aCount; i += 4) {
                    const auto sums = kernels::dot4(row(j),
                        fourRows(aInputs + i * m_inputs, m_inputs), m_inputs);
                    for (std::size_t k = 0; k < sums.size(); ++k) {
                        aSums[(i + k) * m_outputs + j] = m_biases[j] + sums[k];
                    }
                }
                for (; i < aCount; ++i) {
                    aSums[i * m_outputs + j] = m_biases[j] +
                        kernels::dot(row(j), aInputs + i * m_inputs, m_inputs);
                }
            }
        });
}

void DenseLayer::computeInputDeltas(const float* aSumDeltas,
                                    std::size_t aCount, float* aInputDeltas,
                                    ThreadPool* aPool) const {
    aPool->parallelFor(aCount, aCount * m_weights.size(),
        [&](std::size_t aBegin, std::size_t aEnd) {
            for (std::size_t i = aBegin; i < aEnd; ++i) {
                const float* from = aSumDeltas + i * m_outputs;
                float* to = aInputDeltas + i * m_inputs;
                std::fill(to, to + m_inputs, 0.0F);

                std::size_t j = 0;
                for (; j + 4 <= m_outputs; j += 4) {
                    kernels::add4(to,
                        {from[j], from[j + 1], from[j + 2], from[j + 3]},
                        fourRows(row(j), m_inputs), m_inputs);
                }
                for (; j < m_outputs; ++j) {
                    kernels::add(to, from[j], row(j), m_inputs);
                }
            }
        });
}

void DenseLayer::update(const float* aInputs, const float* aSumDeltas,
                        std::size_t aCount, float aRate, ThreadPool* aPool) {
    aPool->parallelFor(m_outputs, aCount * m_weights.size(),
        [&](std::size_t aBegin, std::size_t aEnd) {
            for (std::size_t j = aBegin; j < aEnd; ++j) {
                float* weights = m_weights.data() + j * m_inputs;
                const auto step = [&](std::size_t aRow) {
                    return aRate * aSumDeltas[aRow * m_outputs + j];
                };

                std::size_t i = 0;
                for (; i + 4 <= aCount; i += 4) {
                    const kernels::Quad steps{step(i), step(i + 1),
                                              step(i + 2), step(i + 3)};
                    kernels::add4(weights, steps,
                        fourRows(aInputs + i * m_inputs, m_inputs), m_inputs);
                    m_biases[j] += steps[0] + steps[1] + steps[2] + steps[3];
                }
                for (; i < aCount; ++i) {
                    kernels::add(weights, step(i), aInputs + i * m_inputs,
                                 m_inputs);
                    m_biases[j] += step(i);
                }
            }
        });
}
