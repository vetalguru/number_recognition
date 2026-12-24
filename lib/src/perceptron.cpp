// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#include "include/perceptron.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "include/kernels.hpp"
#include "include/threadpool.hpp"

namespace {
// Shorter loops take less time than waking up the threads
constexpr std::size_t kMinParallelWork = 50'000;
constexpr std::size_t kEvaluationBatch = 64;

// The standard distributions and std::shuffle give different numbers in
// different standard libraries, std::mt19937 itself does not.
double randomFromMinusOneToOne(std::mt19937* aGenerator) {
    constexpr double kHalfRange = 2147483648.0;  // 2^31
    return static_cast<double>((*aGenerator)()) / kHalfRange - 1.0;
}

void shuffle(std::vector<std::size_t>* aValues, std::mt19937* aGenerator) {
    for (std::size_t i = aValues->size(); i > 1; --i) {
        const std::uint64_t random = (*aGenerator)();
        std::swap((*aValues)[i - 1], (*aValues)[(random * i) >> 32U]);
    }
}

// Keeps the spread of the values about the same from layer to layer:
// He initialization for ReLU, Glorot initialization for the rest.
double weightLimit(const Neuron& aNeuron, std::size_t aOutputs) {
    const auto inputs = static_cast<double>(aNeuron.cweights().size());
    if (aNeuron.function() == Neuron::ActivationFunction::RELU) {
        return std::sqrt(6.0 / inputs);
    }
    return std::sqrt(6.0 / (inputs + static_cast<double>(aOutputs)));
}

void softmax(double* aValues, std::size_t aSize) {
    const double largest = *std::max_element(aValues, aValues + aSize);
    double sum = 0.0;
    for (std::size_t i = 0; i < aSize; ++i) {
        aValues[i] = std::exp(aValues[i] - largest);
        sum += aValues[i];
    }
    for (std::size_t i = 0; i < aSize; ++i) {
        aValues[i] /= sum;
    }
}

void parallelFor(ThreadPool* aPool, std::size_t aCount, std::size_t aWork,
                 const ThreadPool::Body& aBody) {
    if (aPool == nullptr || aWork < kMinParallelWork) {
        aBody(0, aCount);
    } else {
        aPool->parallelFor(aCount, aBody);
    }
}
}  // namespace

std::size_t indexOfMax(const std::vector<double>& aValues) noexcept {
    return static_cast<std::size_t>(std::distance(aValues.begin(),
        std::max_element(aValues.begin(), aValues.end())));
}

struct Perceptron::Batch {
    Batch(const std::vector<std::size_t>& aSizes, std::size_t aCapacity)
        : sizes(aSizes)
        , targets(aCapacity * aSizes.back()) {
        for (const std::size_t size : sizes) {
            values.emplace_back(aCapacity * size);
            deltas.emplace_back(aCapacity * size);
        }
    }

    void read(const Samples& aSamples, std::size_t aRow, std::size_t aIndex) {
        aSamples.read(aIndex, values.front().data() + aRow * sizes.front(),
                      targets.data() + aRow * sizes.back());
    }

    std::size_t count = 0;
    std::vector<std::size_t> sizes;
    std::vector<std::vector<double>> values;  // Outputs, layer 0 is the input
    std::vector<std::vector<double>> deltas;  // Layer 0 is not used
    std::vector<double> targets;
};

Perceptron::Perceptron(const std::vector<std::size_t>& aLayers,
                       Neuron::ActivationFunction aHidden, Output aOutput,
                       std::uint32_t aSeed)
    : m_hidden(aHidden)
    , m_output(aOutput) {
    if (aLayers.size() < 2) {
        throw std::invalid_argument(
            "Network must have at least input and output layers");
    }
    if (std::find(aLayers.begin(), aLayers.end(), 0U) != aLayers.end()) {
        throw std::invalid_argument("Network must not have empty layers");
    }

    std::mt19937 generator(aSeed);
    const auto outputFunction = aOutput == Output::SIGMOID
        ? Neuron::ActivationFunction::SIGMOID
        : Neuron::ActivationFunction::LINEAR;
    for (std::size_t i = 1; i < aLayers.size(); ++i) {
        const bool isLast = i + 1 == aLayers.size();
        const Neuron neuron(aLayers[i - 1], isLast ? outputFunction : aHidden);
        const double limit = weightLimit(neuron, aLayers[i]);

        auto& layer = m_layers.emplace_back(aLayers[i], neuron);
        for (auto& item : layer) {
            for (double& weight : item.weights()) {
                weight = limit * randomFromMinusOneToOne(&generator);
            }
        }
    }
}

std::size_t Perceptron::inputSize() const noexcept {
    return m_layers.front().front().cweights().size();
}

std::size_t Perceptron::outputSize() const noexcept {
    return m_layers.back().size();
}

std::vector<std::size_t> Perceptron::architecture() const {
    std::vector<std::size_t> result{inputSize()};
    for (const auto& layer : m_layers) {
        result.push_back(layer.size());
    }
    return result;
}

const std::vector<std::vector<Neuron>>& Perceptron::layers() const noexcept {
    return m_layers;
}

Neuron::ActivationFunction Perceptron::hiddenFunction() const noexcept {
    return m_hidden;
}

Perceptron::Output Perceptron::output() const noexcept {
    return m_output;
}

void Perceptron::setNeuron(std::size_t aLayer, std::size_t aNeuron,
                           const std::vector<double>& aWeights, double aBias) {
    Neuron& neuron = m_layers.at(aLayer).at(aNeuron);
    if (aWeights.size() != neuron.cweights().size()) {
        throw std::invalid_argument("Wrong number of weights for the neuron");
    }
    neuron.weights() = aWeights;
    neuron.setBias(aBias);
}

std::vector<double> Perceptron::predict(
        const std::vector<double>& aInput) const {
    std::vector<double> values = aInput;
    for (const auto& layer : m_layers) {
        std::vector<double> next;
        next.reserve(layer.size());
        for (const auto& neuron : layer) {
            next.push_back(neuron.output(values));
        }
        values = std::move(next);
    }
    if (m_output == Output::SOFTMAX) {
        softmax(values.data(), values.size());
    }
    return values;
}

void Perceptron::checkSamples(const Samples& aSamples) const {
    if (aSamples.count == 0 || !aSamples.read) {
        throw std::invalid_argument("There are no samples");
    }
    if (aSamples.inputSize != inputSize() ||
        aSamples.targetSize != outputSize()) {
        throw std::invalid_argument(
            "The samples do not match the size of the network");
    }
}

void Perceptron::forward(Batch* aBatch, ThreadPool* aPool) const {
    const std::size_t count = aBatch->count;
    for (std::size_t i = 0; i < m_layers.size(); ++i) {
        const auto& layer = m_layers[i];
        const std::size_t inputs = aBatch->sizes[i];
        const std::size_t outputs = layer.size();
        const double* in = aBatch->values[i].data();
        double* out = aBatch->values[i + 1].data();

        parallelFor(aPool, outputs, count * inputs * outputs,
            [&](std::size_t aBegin, std::size_t aEnd) {
                for (std::size_t j = aBegin; j < aEnd; ++j) {
                    const Neuron& neuron = layer[j];
                    const double* weights = neuron.cweights().data();
                    const double bias = neuron.bias();

                    std::size_t row = 0;
                    for (; row + 4 <= count; row += 4) {
                        const double* x = in + row * inputs;
                        const auto sums = kernels::dot4(weights,
                            {x, x + inputs, x + 2 * inputs, x + 3 * inputs},
                            inputs);
                        for (std::size_t k = 0; k < sums.size(); ++k) {
                            out[(row + k) * outputs + j] =
                                neuron.activate(bias + sums[k]);
                        }
                    }
                    for (; row < count; ++row) {
                        out[row * outputs + j] = neuron.activate(bias +
                            kernels::dot(weights, in + row * inputs, inputs));
                    }
                }
            });
    }

    if (m_output == Output::SOFTMAX) {
        for (std::size_t row = 0; row < count; ++row) {
            softmax(aBatch->values.back().data() + row * outputSize(),
                    outputSize());
        }
    }
}

// A delta is minus the derivative of the loss by the sum that goes into the
// activation function. Returns the loss of the batch.
double Perceptron::computeOutputDeltas(Batch* aBatch) const {
    const std::vector<double>& values = aBatch->values.back();
    std::vector<double>& deltas = aBatch->deltas.back();
    const std::size_t size = aBatch->count * outputSize();

    double loss = 0.0;
    for (std::size_t i = 0; i < size; ++i) {
        const double target = aBatch->targets[i];
        const double error = target - values[i];
        if (m_output == Output::SOFTMAX) {
            deltas[i] = error;
            if (target > 0.0) {
                // Not std::max: it would hide NaN
                const double value = values[i] < 1e-300 ? 1e-300 : values[i];
                loss -= target * std::log(value);
            }
        } else {
            deltas[i] = error *
                m_layers.back().front().derivativeFromOutput(values[i]);
            loss += 0.5 * error * error;
        }
    }
    return loss;
}

void Perceptron::propagateDeltas(Batch* aBatch, ThreadPool* aPool) const {
    for (std::size_t i = m_layers.size() - 1; i > 0; --i) {
        // From layer i + 1 of the batch back to layer i
        const auto& next = m_layers[i];
        const Neuron& neuron = m_layers[i - 1].front();
        const std::size_t size = aBatch->sizes[i];
        const std::size_t nextSize = next.size();
        const double* values = aBatch->values[i].data();
        const double* nextDeltas = aBatch->deltas[i + 1].data();
        double* deltas = aBatch->deltas[i].data();

        parallelFor(aPool, aBatch->count, aBatch->count * size * nextSize,
            [&](std::size_t aBegin, std::size_t aEnd) {
                for (std::size_t row = aBegin; row < aEnd; ++row) {
                    double* out = deltas + row * size;
                    const double* in = nextDeltas + row * nextSize;
                    std::fill(out, out + size, 0.0);

                    std::size_t j = 0;
                    for (; j + 4 <= nextSize; j += 4) {
                        kernels::add4(out,
                            {in[j], in[j + 1], in[j + 2], in[j + 3]},
                            {next[j].cweights().data(),
                             next[j + 1].cweights().data(),
                             next[j + 2].cweights().data(),
                             next[j + 3].cweights().data()}, size);
                    }
                    for (; j < nextSize; ++j) {
                        kernels::add(out, in[j], next[j].cweights().data(),
                                     size);
                    }

                    const double* value = values + row * size;
                    for (std::size_t k = 0; k < size; ++k) {
                        out[k] *= neuron.derivativeFromOutput(value[k]);
                    }
                }
            });
    }
}

// Each thread owns some neurons and adds the samples up in the same order, so
// the result does not depend on the number of threads.
void Perceptron::updateWeights(const Batch& aBatch, double aLearningRate,
                               ThreadPool* aPool) {
    const std::size_t count = aBatch.count;
    const double rate = aLearningRate / static_cast<double>(count);
    for (std::size_t i = 0; i < m_layers.size(); ++i) {
        auto& layer = m_layers[i];
        const std::size_t inputs = aBatch.sizes[i];
        const std::size_t outputs = layer.size();
        const double* in = aBatch.values[i].data();
        const double* deltas = aBatch.deltas[i + 1].data();

        parallelFor(aPool, outputs, count * inputs * outputs,
            [&](std::size_t aBegin, std::size_t aEnd) {
                for (std::size_t j = aBegin; j < aEnd; ++j) {
                    double* weights = layer[j].weights().data();
                    double bias = layer[j].bias();
                    const auto step = [&](std::size_t aRow) {
                        const double value = rate * deltas[aRow * outputs + j];
                        bias += value;
                        return value;
                    };

                    std::size_t row = 0;
                    for (; row + 4 <= count; row += 4) {
                        const double* x = in + row * inputs;
                        kernels::add4(weights,
                            {step(row), step(row + 1), step(row + 2),
                             step(row + 3)},
                            {x, x + inputs, x + 2 * inputs, x + 3 * inputs},
                            inputs);
                    }
                    for (; row < count; ++row) {
                        kernels::add(weights, step(row), in + row * inputs,
                                     inputs);
                    }
                    layer[j].setBias(bias);
                }
            });
    }
}

TrainingResult Perceptron::train(const Samples& aSamples,
                                 const TrainingOptions& aOptions) {
    checkSamples(aSamples);
    if (aOptions.epochs < 1 || aOptions.batchSize < 1 ||
        !std::isfinite(aOptions.learningRate) || aOptions.learningRate <= 0) {
        throw std::invalid_argument("Wrong training options");
    }

    std::vector<std::size_t> order(aSamples.count);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::mt19937 generator(aOptions.seed);

    ThreadPool pool(aOptions.threads);
    Batch batch(architecture(), std::min(aOptions.batchSize, aSamples.count));

    for (int epoch = 1; epoch <= aOptions.epochs; ++epoch) {
        shuffle(&order, &generator);
        double loss = 0.0;

        for (std::size_t first = 0; first < order.size();
                first += aOptions.batchSize) {
            if (aOptions.isCancelled && aOptions.isCancelled()) {
                return TrainingResult::CANCELLED;
            }

            batch.count = std::min(aOptions.batchSize, order.size() - first);
            for (std::size_t row = 0; row < batch.count; ++row) {
                batch.read(aSamples, row, order[first + row]);
            }

            forward(&batch, &pool);
            loss += computeOutputDeltas(&batch);
            if (!std::isfinite(loss)) {
                return TrainingResult::DIVERGED;
            }
            propagateDeltas(&batch, &pool);
            updateWeights(batch, aOptions.learningRate, &pool);
        }

        if (aOptions.onEpoch) {
            aOptions.onEpoch({epoch, aOptions.epochs,
                              loss / static_cast<double>(order.size())});
        }
    }
    return TrainingResult::COMPLETED;
}

Evaluation Perceptron::evaluate(const Samples& aSamples,
                                unsigned aThreads) const {
    checkSamples(aSamples);

    ThreadPool pool(aThreads);
    Batch batch(architecture(), std::min(kEvaluationBatch, aSamples.count));
    Evaluation result;
    result.count = aSamples.count;

    const auto size = static_cast<std::ptrdiff_t>(outputSize());
    const auto largest = [&](const std::vector<double>& aRows,
                             std::size_t aRow) {
        const auto begin =
            aRows.begin() + static_cast<std::ptrdiff_t>(aRow) * size;
        return std::distance(begin, std::max_element(begin, begin + size));
    };

    for (std::size_t first = 0; first < aSamples.count;
            first += kEvaluationBatch) {
        batch.count = std::min(kEvaluationBatch, aSamples.count - first);
        for (std::size_t row = 0; row < batch.count; ++row) {
            batch.read(aSamples, row, first + row);
        }
        forward(&batch, &pool);
        for (std::size_t row = 0; row < batch.count; ++row) {
            if (largest(batch.values.back(), row) ==
                largest(batch.targets, row)) {
                ++result.correct;
            }
        }
    }
    return result;
}
