// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include "include/trainer.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "include/threadpool.hpp"

namespace {
constexpr std::size_t kEvaluationBatch = 64;

// std::shuffle gives different orders in different standard libraries
void shuffle(std::vector<std::size_t>* aValues, std::mt19937* aGenerator) {
    for (std::size_t i = aValues->size(); i > 1; --i) {
        const std::uint64_t random = (*aGenerator)();
        std::swap((*aValues)[i - 1], (*aValues)[(random * i) >> 32U]);
    }
}

void checkSamples(const Network& aNetwork, const Samples& aSamples) {
    if (aSamples.count == 0 || !aSamples.read) {
        throw std::invalid_argument("There are no samples");
    }
    if (aSamples.inputSize != aNetwork.inputs() ||
        aSamples.targetSize != aNetwork.outputs()) {
        throw std::invalid_argument(
            "The samples do not match the size of the network");
    }
}

bool hasFiniteWeights(const Network& aNetwork) {
    const auto areFinite = [](const std::vector<float>& aValues) {
        return std::all_of(aValues.begin(), aValues.end(),
                           [](float aValue) { return std::isfinite(aValue); });
    };
    return std::all_of(aNetwork.layers().begin(), aNetwork.layers().end(),
        [&](const DenseLayer& aLayer) {
            return areFinite(aLayer.weights()) && areFinite(aLayer.biases());
        });
}

void readSample(const Samples& aSamples, std::size_t aIndex, std::size_t aRow,
                Network::Batch* aBatch) {
    aSamples.read(aIndex,
                  aBatch->values.front().data() + aRow * aSamples.inputSize,
                  aBatch->targets.data() + aRow * aSamples.targetSize);
}

std::ptrdiff_t indexOfMaxInRow(const std::vector<float>& aRows,
                               std::size_t aRow, std::size_t aSize) {
    const float* begin = aRows.data() + aRow * aSize;
    return std::distance(begin, std::max_element(begin, begin + aSize));
}
}  // namespace

Trainer::Trainer(const TrainingConfig& aConfig)
    : m_config(aConfig) {
    check(aConfig);
}

void Trainer::setOnEpoch(std::function<void(const EpochReport&)> aOnEpoch) {
    m_onEpoch = std::move(aOnEpoch);
}

void Trainer::setIsCancelled(std::function<bool()> aIsCancelled) {
    m_isCancelled = std::move(aIsCancelled);
}

TrainingResult Trainer::train(Network* aNetwork,
                              const Samples& aSamples) const {
    checkSamples(*aNetwork, aSamples);

    const double learningRate = m_config.learningRate > 0.0
        ? m_config.learningRate : aNetwork->suggestedLearningRate();
    std::vector<std::size_t> order(aSamples.count);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::mt19937 generator(m_config.seed);

    ThreadPool pool(m_config.threads);
    Network::Batch batch = aNetwork->createBatch(
        std::min(m_config.batchSize, aSamples.count));

    for (int epoch = 1; epoch <= m_config.epochs; ++epoch) {
        shuffle(&order, &generator);
        double loss = 0.0;

        for (std::size_t first = 0; first < order.size();
                first += m_config.batchSize) {
            if (m_isCancelled && m_isCancelled()) {
                return TrainingResult::CANCELLED;
            }

            batch.count = std::min(m_config.batchSize, order.size() - first);
            for (std::size_t row = 0; row < batch.count; ++row) {
                readSample(aSamples, order[first + row], row, &batch);
            }
            aNetwork->forward(&batch, &pool);
            loss += aNetwork->learn(&batch, learningRate, &pool);
            if (!std::isfinite(loss)) {
                return TrainingResult::DIVERGED;
            }
        }

        // The answers can look fine even with broken weights
        if (!hasFiniteWeights(*aNetwork)) {
            return TrainingResult::DIVERGED;
        }
        if (m_onEpoch) {
            m_onEpoch({epoch, m_config.epochs,
                       loss / static_cast<double>(order.size())});
        }
    }
    return TrainingResult::COMPLETED;
}

double Evaluation::accuracy() const noexcept {
    return count == 0 ? 0.0 : static_cast<double>(correct) /
                                  static_cast<double>(count);
}

Evaluation evaluate(const Network& aNetwork, const Samples& aSamples,
                    unsigned aThreads) {
    checkSamples(aNetwork, aSamples);

    ThreadPool pool(aThreads);
    Network::Batch batch =
        aNetwork.createBatch(std::min(kEvaluationBatch, aSamples.count));
    Evaluation result;
    result.count = aSamples.count;

    for (std::size_t first = 0; first < aSamples.count;
            first += kEvaluationBatch) {
        batch.count = std::min(kEvaluationBatch, aSamples.count - first);
        for (std::size_t row = 0; row < batch.count; ++row) {
            readSample(aSamples, first + row, row, &batch);
        }
        aNetwork.forward(&batch, &pool);
        for (std::size_t row = 0; row < batch.count; ++row) {
            const std::size_t size = aNetwork.outputs();
            if (indexOfMaxInRow(batch.values.back(), row, size) ==
                indexOfMaxInRow(batch.targets, row, size)) {
                ++result.correct;
            }
        }
    }
    return result;
}
