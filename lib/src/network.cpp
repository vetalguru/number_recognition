// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include "include/network.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "include/threadpool.hpp"

namespace {
// Runs the loop of an activation function over the rows of a matrix
void forRows(ThreadPool* aPool, std::size_t aRows, std::size_t aRowSize,
             const ThreadPool::Body& aBody) {
    // The exponent takes about this many multiplications
    constexpr std::size_t kValueWork = 20;
    aPool->parallelFor(aRows, aRows * aRowSize * kValueWork, aBody);
}
}  // namespace

std::size_t indexOfMax(const std::vector<float>& aValues) noexcept {
    return static_cast<std::size_t>(std::distance(aValues.begin(),
        std::max_element(aValues.begin(), aValues.end())));
}

Network::Network(const NetworkConfig& aConfig, std::uint32_t aSeed)
    : m_loss(&findLoss(aConfig.loss)) {
    check(aConfig);

    std::mt19937 generator(aSeed);
    std::size_t size = aConfig.inputs;
    const auto addLayer = [&](std::size_t aSize, const Activation& aFunction) {
        m_layers.emplace_back(size, aSize).randomize(
            aFunction.weightLimit(size, aSize), &generator);
        size = aSize;
    };
    for (const LayerConfig& layer : aConfig.hidden) {
        m_activations.push_back(&findActivation(layer.activation));
        addLayer(layer.size, *m_activations.back());
    }
    addLayer(aConfig.outputs, findActivation("logistic"));
}

std::size_t Network::inputs() const noexcept {
    return m_layers.front().inputs();
}

std::size_t Network::outputs() const noexcept {
    return m_layers.back().outputs();
}

NetworkConfig Network::config() const {
    NetworkConfig result;
    result.inputs = inputs();
    result.hidden.clear();
    for (std::size_t i = 0; i < m_activations.size(); ++i) {
        result.hidden.push_back(
            {m_layers[i].outputs(), m_activations[i]->name()});
    }
    result.outputs = outputs();
    result.loss = m_loss->name();
    return result;
}

double Network::suggestedLearningRate() const noexcept {
    constexpr double kWithoutHiddenLayers = 0.1;
    if (m_activations.empty()) {
        return kWithoutHiddenLayers;
    }
    double result = m_activations.front()->learningRate();
    for (const Activation* activation : m_activations) {
        result = std::min(result, activation->learningRate());
    }
    return result;
}

const std::vector<DenseLayer>& Network::layers() const noexcept {
    return m_layers;
}

void Network::setWeights(std::size_t aLayer, std::vector<float> aWeights,
                         std::vector<float> aBiases) {
    m_layers.at(aLayer).setWeights(std::move(aWeights), std::move(aBiases));
}

Network::Batch Network::createBatch(std::size_t aCapacity) const {
    Batch result;
    result.values.emplace_back(aCapacity * inputs());
    for (const DenseLayer& layer : m_layers) {
        result.values.emplace_back(aCapacity * layer.outputs());
        result.deltas.emplace_back(aCapacity * layer.outputs());
    }
    result.targets.resize(aCapacity * outputs());
    return result;
}

std::vector<float> Network::predict(const std::vector<float>& aInput) const {
    if (aInput.size() != inputs()) {
        throw std::invalid_argument("Wrong size of the input");
    }
    ThreadPool pool(1);
    Batch batch = createBatch(1);
    batch.count = 1;
    batch.values.front() = aInput;
    forward(&batch, &pool);
    return std::move(batch.values.back());
}

void Network::forward(Batch* aBatch, ThreadPool* aPool) const {
    for (std::size_t i = 0; i < m_layers.size(); ++i) {
        const DenseLayer& layer = m_layers[i];
        float* output = aBatch->values[i + 1].data();
        layer.computeSums(aBatch->values[i].data(), aBatch->count, output,
                          aPool);
        if (i < m_activations.size()) {
            const std::size_t size = layer.outputs();
            forRows(aPool, aBatch->count, size,
                [&](std::size_t aBegin, std::size_t aEnd) {
                    m_activations[i]->apply(output + aBegin * size,
                                            (aEnd - aBegin) * size);
                });
        }
    }

    float* answers = aBatch->values.back().data();
    for (std::size_t row = 0; row < aBatch->count; ++row) {
        m_loss->toAnswer(answers + row * outputs(), outputs());
    }
}

double Network::learn(Batch* aBatch, double aLearningRate, ThreadPool* aPool) {
    double loss = 0.0;
    for (std::size_t row = 0; row < aBatch->count; ++row) {
        const std::size_t first = row * outputs();
        loss += m_loss->compute(aBatch->values.back().data() + first,
                                aBatch->targets.data() + first,
                                aBatch->deltas.back().data() + first,
                                outputs());
    }
    if (!std::isfinite(loss)) {
        return loss;
    }

    // All the deltas are computed with the old weights
    for (std::size_t i = m_layers.size() - 1; i > 0; --i) {
        float* deltas = aBatch->deltas[i - 1].data();
        m_layers[i].computeInputDeltas(aBatch->deltas[i].data(),
                                       aBatch->count, deltas, aPool);
        m_activations[i - 1]->multiplyByDerivative(
            aBatch->values[i].data(), deltas,
            aBatch->count * m_layers[i].inputs());
    }

    const auto rate = static_cast<float>(
        aLearningRate / static_cast<double>(aBatch->count));
    for (std::size_t i = 0; i < m_layers.size(); ++i) {
        m_layers[i].update(aBatch->values[i].data(), aBatch->deltas[i].data(),
                           aBatch->count, rate, aPool);
    }
    return loss;
}
