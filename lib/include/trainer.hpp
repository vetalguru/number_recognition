// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_TRAINER_HPP_
#define LIB_INCLUDE_TRAINER_HPP_

#include <cstddef>
#include <functional>

#include "include/config.hpp"
#include "include/network.hpp"
#include "include/samples.hpp"

struct EpochReport {
    int epoch = 0;  // Counted from 1
    int epochs = 0;
    double loss = 0.0;  // Average for one sample
};

enum class TrainingResult {
    COMPLETED,
    CANCELLED,
    DIVERGED  // The weights overflowed: the learning rate is too high
};

// Trains networks by stochastic gradient descent on small shuffled batches
class Trainer {
 public:
    // Throws std::invalid_argument if the settings are wrong
    explicit Trainer(const TrainingConfig& aConfig);

    // Is called after each epoch
    void setOnEpoch(std::function<void(const EpochReport&)> aOnEpoch);
    // Is polled before each batch. The training stops when it returns true.
    void setIsCancelled(std::function<bool()> aIsCancelled);

    // Throws std::invalid_argument if the samples don't match the network
    TrainingResult train(Network* aNetwork, const Samples& aSamples) const;

 private:
    TrainingConfig m_config;
    std::function<void(const EpochReport&)> m_onEpoch;
    std::function<bool()> m_isCancelled;
};

struct Evaluation {
    std::size_t correct = 0;
    std::size_t count = 0;

    double accuracy() const noexcept;
};

// Counts the samples where the largest answer is the expected one.
// Throws std::invalid_argument if the samples don't match the network.
Evaluation evaluate(const Network& aNetwork, const Samples& aSamples,
                    unsigned aThreads = 0);

#endif  // LIB_INCLUDE_TRAINER_HPP_
