// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <tuple>
#include <vector>

#include "include/perceptron.hpp"

namespace {
using Function = Neuron::ActivationFunction;
using Output = Perceptron::Output;
using Matrix = std::vector<std::vector<double>>;

Samples toSamples(const Matrix& aInputs, const Matrix& aTargets) {
    Samples result;
    result.count = aInputs.size();
    result.inputSize = aInputs.front().size();
    result.targetSize = aTargets.front().size();
    result.read = [&aInputs, &aTargets](std::size_t aIndex, double* aInput,
                                        double* aTarget) {
        std::copy(aInputs[aIndex].begin(), aInputs[aIndex].end(), aInput);
        std::copy(aTargets[aIndex].begin(), aTargets[aIndex].end(), aTarget);
    };
    return result;
}

const Matrix kXorInputs{{0, 0}, {0, 1}, {1, 0}, {1, 1}};
const Matrix kXorTargets{{1, 0}, {0, 1}, {0, 1}, {1, 0}};

// Enough samples and neurons to make the network use its threads
constexpr std::size_t kManyInputs = 50;

Matrix manyInputs() {
    Matrix result(70, std::vector<double>(kManyInputs));
    for (std::size_t i = 0; i < result.size(); ++i) {
        for (std::size_t j = 0; j < kManyInputs; ++j) {
            result[i][j] = static_cast<double>((i * 7 + j * j) % 11) / 10.0;
        }
    }
    return result;
}

Matrix manyTargets() {
    Matrix result(70, std::vector<double>(3, 0.0));
    for (std::size_t i = 0; i < result.size(); ++i) {
        result[i][i % 3] = 1.0;
    }
    return result;
}

std::vector<double> parameters(const Perceptron& aNetwork) {
    std::vector<double> result;
    for (const auto& layer : aNetwork.layers()) {
        for (const auto& neuron : layer) {
            result.insert(result.end(), neuron.cweights().begin(),
                          neuron.cweights().end());
            result.push_back(neuron.bias());
        }
    }
    return result;
}

Perceptron withParameters(Perceptron aNetwork,
                          const std::vector<double>& aValues) {
    auto next = aValues.begin();
    const auto architecture = aNetwork.architecture();
    for (std::size_t i = 1; i < architecture.size(); ++i) {
        const auto inputs = static_cast<std::ptrdiff_t>(architecture[i - 1]);
        for (std::size_t j = 0; j < architecture[i]; ++j) {
            aNetwork.setNeuron(i - 1, j, {next, next + inputs},
                               *(next + inputs));
            next += inputs + 1;
        }
    }
    return aNetwork;
}

double averageLoss(const Perceptron& aNetwork, const Matrix& aInputs,
                   const Matrix& aTargets) {
    double loss = 0.0;
    for (std::size_t i = 0; i < aInputs.size(); ++i) {
        const auto output = aNetwork.predict(aInputs[i]);
        for (std::size_t j = 0; j < output.size(); ++j) {
            const double target = aTargets[i][j];
            loss += aNetwork.output() == Output::SOFTMAX
                ? -target * std::log(output[j])
                : 0.5 * (target - output[j]) * (target - output[j]);
        }
    }
    return loss / static_cast<double>(aInputs.size());
}
}  // namespace

class GradientTest
    : public ::testing::TestWithParam<std::tuple<Function, Output>> {};

// One training step must go exactly against the gradient of the loss, and
// the gradient is measured by moving each weight a little
TEST_P(GradientTest, TrainingStepMatchesNumericGradient) {
    constexpr double step = 1e-5;
    constexpr double learningRate = 0.01;
    const auto [hidden, output] = GetParam();
    const Matrix inputs{{0.1, 0.9, -0.4}, {0.7, -0.2, 0.3}, {-0.6, 0.5, 0.8},
                        {0.2, 0.4, 0.6}, {0.9, -0.8, 0.1}, {-0.3, -0.5, 0.7}};
    const Matrix targets{{1, 0}, {0, 1}, {1, 0}, {0, 1}, {0, 1}, {1, 0}};
    const Perceptron before({3, 6, 5, 2}, hidden, output, 7);

    Perceptron after = before;
    TrainingOptions options;
    options.epochs = 1;
    options.learningRate = learningRate;
    options.batchSize = inputs.size();
    double reportedLoss = 0.0;
    options.onEpoch = [&](const EpochReport& aReport) {
        reportedLoss = aReport.loss;
    };
    ASSERT_EQ(after.train(toSamples(inputs, targets), options),
              TrainingResult::COMPLETED);

    EXPECT_NEAR(reportedLoss, averageLoss(before, inputs, targets), 1e-12);
    const auto oldValues = parameters(before);
    const auto newValues = parameters(after);
    for (std::size_t i = 0; i < oldValues.size(); ++i) {
        auto moved = oldValues;
        moved[i] = oldValues[i] + step;
        const double up =
            averageLoss(withParameters(before, moved), inputs, targets);
        moved[i] = oldValues[i] - step;
        const double down =
            averageLoss(withParameters(before, moved), inputs, targets);

        const double gradient = (up - down) / (2 * step);
        EXPECT_NEAR((oldValues[i] - newValues[i]) / learningRate, gradient,
                    1e-7) << "parameter " << i;
    }
}

INSTANTIATE_TEST_SUITE_P(Functions, GradientTest,
    ::testing::Combine(::testing::Values(Function::SIGMOID, Function::RELU),
                       ::testing::Values(Output::SIGMOID, Output::SOFTMAX)));

TEST(PerceptronTest, LearnsXor) {
    for (const auto output : {Output::SIGMOID, Output::SOFTMAX}) {
        Perceptron network({2, 8, 2}, Function::SIGMOID, output);
        TrainingOptions options;
        options.epochs = 3000;
        options.learningRate = 2.0;
        options.batchSize = 4;
        options.threads = 1;
        const auto samples = toSamples(kXorInputs, kXorTargets);

        ASSERT_EQ(network.train(samples, options), TrainingResult::COMPLETED);

        EXPECT_EQ(network.evaluate(samples, 1).correct, 4U);
        EXPECT_DOUBLE_EQ(network.evaluate(samples, 1).accuracy(), 1.0);
        EXPECT_GT(network.predict({0, 1})[1], 0.8);
        EXPECT_GT(network.predict({1, 1})[0], 0.8);
    }
}

TEST(PerceptronTest, ResultDoesNotDependOnThreads) {
    const Matrix inputs = manyInputs();
    const Matrix targets = manyTargets();
    std::vector<std::vector<double>> results;
    for (const unsigned threads : {1U, 2U, 5U}) {
        Perceptron network({kManyInputs, 40, 30, 3});
        TrainingOptions options;
        options.epochs = 3;
        options.threads = threads;
        network.train(toSamples(inputs, targets), options);
        results.push_back(parameters(network));
    }

    EXPECT_EQ(results[0], results[1]);
    EXPECT_EQ(results[0], results[2]);
}

TEST(PerceptronTest, SeedSetsTheOrderAndTheFirstWeights) {
    const auto train = [](std::uint32_t aNetworkSeed, std::uint32_t aSeed) {
        const Matrix inputs = manyInputs();
        const Matrix targets = manyTargets();
        Perceptron network({kManyInputs, 5, 3}, Function::RELU,
                           Output::SOFTMAX, aNetworkSeed);
        TrainingOptions options;
        options.epochs = 1;
        options.seed = aSeed;
        network.train(toSamples(inputs, targets), options);
        return parameters(network);
    };

    EXPECT_EQ(train(1, 1), train(1, 1));
    EXPECT_NE(train(1, 1), train(2, 1));
    EXPECT_NE(train(1, 1), train(1, 2));
}

TEST(PerceptronTest, EvaluateAgreesWithPredict) {
    const Matrix inputs = manyInputs();
    const Matrix targets = manyTargets();
    const Perceptron network({kManyInputs, 20, 3});

    std::size_t correct = 0;
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        if (indexOfMax(network.predict(inputs[i])) == indexOfMax(targets[i])) {
            ++correct;
        }
    }
    const Evaluation evaluation =
        network.evaluate(toSamples(inputs, targets));

    EXPECT_EQ(evaluation.count, inputs.size());
    EXPECT_EQ(evaluation.correct, correct);
}

TEST(PerceptronTest, SoftmaxGivesProbabilities) {
    Perceptron network({1, 3});
    network.setNeuron(0, 0, {1000.0}, 0.0);
    network.setNeuron(0, 1, {1000.0}, 0.0);
    network.setNeuron(0, 2, {-1000.0}, 0.0);

    const auto output = network.predict({1.0});

    EXPECT_DOUBLE_EQ(output[0], 0.5);
    EXPECT_DOUBLE_EQ(output[1], 0.5);
    EXPECT_DOUBLE_EQ(output[2], 0.0);
}

TEST(PerceptronTest, ReportsEpochs) {
    Perceptron network({2, 4, 2});
    TrainingOptions options;
    options.epochs = 3;
    std::vector<int> epochs;
    options.onEpoch = [&](const EpochReport& aReport) {
        EXPECT_EQ(aReport.epochs, 3);
        EXPECT_GT(aReport.loss, 0.0);
        epochs.push_back(aReport.epoch);
    };

    network.train(toSamples(kXorInputs, kXorTargets), options);

    EXPECT_EQ(epochs, (std::vector<int>{1, 2, 3}));
}

TEST(PerceptronTest, StopsWhenCancelled) {
    Perceptron network({2, 4, 2});
    const auto before = parameters(network);
    TrainingOptions options;
    options.isCancelled = [] { return true; };

    EXPECT_EQ(network.train(toSamples(kXorInputs, kXorTargets), options),
              TrainingResult::CANCELLED);
    EXPECT_EQ(parameters(network), before);
}

TEST(PerceptronTest, ReportsOverflow) {
    const Matrix inputs{{1e200, 1e200}, {-1e200, 1e200}};
    const Matrix targets{{1, 0}, {0, 1}};
    Perceptron network({2, 4, 2});
    TrainingOptions options;
    options.learningRate = 1e200;

    EXPECT_EQ(network.train(toSamples(inputs, targets), options),
              TrainingResult::DIVERGED);
}

TEST(PerceptronTest, RejectsWrongLayers) {
    EXPECT_THROW(Perceptron({}), std::invalid_argument);
    EXPECT_THROW(Perceptron(std::vector<std::size_t>{5}),
                 std::invalid_argument);
    EXPECT_THROW(Perceptron({5, 0, 2}), std::invalid_argument);
}

TEST(PerceptronTest, RejectsWrongOptions) {
    Perceptron network({2, 2});
    const auto samples = toSamples(kXorInputs, kXorTargets);
    const auto train = [&](int aEpochs, double aRate, std::size_t aBatch) {
        TrainingOptions options;
        options.epochs = aEpochs;
        options.learningRate = aRate;
        options.batchSize = aBatch;
        network.train(samples, options);
    };

    EXPECT_THROW(train(0, 0.1, 1), std::invalid_argument);
    EXPECT_THROW(train(1, 0.0, 1), std::invalid_argument);
    EXPECT_THROW(train(1, NAN, 1), std::invalid_argument);
    EXPECT_THROW(train(1, 0.1, 0), std::invalid_argument);
}

TEST(PerceptronTest, RejectsWrongSamples) {
    const auto samples = toSamples(kXorInputs, kXorTargets);
    Samples empty = samples;
    empty.count = 0;

    EXPECT_THROW(Perceptron({3, 2}).evaluate(samples), std::invalid_argument);
    EXPECT_THROW(Perceptron({2, 3}).evaluate(samples), std::invalid_argument);
    EXPECT_THROW(Perceptron({2, 2}).evaluate(empty), std::invalid_argument);
    EXPECT_THROW(Perceptron({2, 2}).predict({1.0}), std::invalid_argument);
    EXPECT_DOUBLE_EQ(Evaluation().accuracy(), 0.0);
}

TEST(PerceptronTest, SetNeuronChecksIndexes) {
    Perceptron network({2, 3, 1});

    EXPECT_THROW(network.setNeuron(2, 0, {1, 1}, 0), std::out_of_range);
    EXPECT_THROW(network.setNeuron(0, 3, {1, 1}, 0), std::out_of_range);
    EXPECT_THROW(network.setNeuron(0, 0, {1}, 0), std::invalid_argument);
    EXPECT_NO_THROW(network.setNeuron(0, 2, {1, 1}, 0));
}
