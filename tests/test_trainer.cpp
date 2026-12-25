// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "include/testsamples.hpp"
#include "include/trainer.hpp"

namespace {
std::vector<float> trainedParameters(const TrainingConfig& aConfig) {
    const TestSamples samples = manySamples();
    Network network(networkFor(samples, {{60, "tanh"}, {50, "relu"}}));
    Trainer(aConfig).train(&network, samples.samples());
    return parameters(network);
}

TrainingConfig shortTraining() {
    TrainingConfig result;
    result.epochs = 2;
    result.threads = 1;
    return result;
}
}  // namespace

class LearnsXorTest : public ::testing::TestWithParam<std::string> {};

TEST_P(LearnsXorTest, WithEachActivation) {
    const TestSamples samples = xorSamples();
    for (const std::string& loss : lossNames()) {
        NetworkConfig config = networkFor(samples, {{16, GetParam()}});
        config.loss = loss;
        TrainingConfig training;
        training.epochs = kMaxEpochs;
        training.learningRate = 2.0 * findActivation(GetParam()).learningRate();
        training.batchSize = 4;
        training.threads = 1;
        Network network(config, 2);
        // With small weights hard-sigmoid is a straight line, and no line
        // solves this task
        std::vector<float> weights = network.layers().front().weights();
        for (float& weight : weights) {
            weight *= 8.0F;
        }
        network.setWeights(0, weights, network.layers().front().biases());
        const Trainer trainer(training);

        Evaluation evaluation;
        for (int i = 0; i < 50 && evaluation.correct < 4; ++i) {
            ASSERT_EQ(trainer.train(&network, samples.samples()),
                      TrainingResult::COMPLETED);
            evaluation = evaluate(network, samples.samples(), 1);
        }
        EXPECT_EQ(evaluation.count, 4U);
        EXPECT_EQ(evaluation.correct, 4U) << loss;
    }
}

INSTANTIATE_TEST_SUITE_P(All, LearnsXorTest,
    ::testing::ValuesIn(activationNames()));

TEST(TrainerTest, ResultDoesNotDependOnThreads) {
    TrainingConfig config = shortTraining();
    const auto expected = trainedParameters(config);
    for (const unsigned threads : {2U, 5U}) {
        config.threads = threads;
        EXPECT_EQ(trainedParameters(config), expected);
    }
}

TEST(TrainerTest, SeedSetsTheOrder) {
    TrainingConfig config = shortTraining();
    const auto first = trainedParameters(config);
    EXPECT_EQ(trainedParameters(config), first);
    config.seed = 2;
    EXPECT_NE(trainedParameters(config), first);
}

TEST(TrainerTest, ZeroLearningRateIsTheSuggestedOne) {
    TrainingConfig config = shortTraining();
    const auto automatic = trainedParameters(config);
    config.learningRate = findActivation("relu").learningRate();
    EXPECT_EQ(trainedParameters(config), automatic);
}

TEST(TrainerTest, ReportsEpochs) {
    const TestSamples samples = xorSamples();
    Network network(networkFor(samples, {{4, "relu"}}));
    TrainingConfig config;
    config.epochs = 3;
    Trainer trainer(config);
    std::vector<int> epochs;
    trainer.setOnEpoch([&](const EpochReport& aReport) {
        EXPECT_EQ(aReport.epochs, 3);
        EXPECT_GT(aReport.loss, 0.0);
        epochs.push_back(aReport.epoch);
    });

    trainer.train(&network, samples.samples());

    EXPECT_EQ(epochs, (std::vector<int>{1, 2, 3}));
}

TEST(TrainerTest, StopsWhenCancelled) {
    const TestSamples samples = xorSamples();
    Network network(networkFor(samples, {{4, "relu"}}));
    const auto before = parameters(network);
    Trainer trainer{TrainingConfig()};
    trainer.setIsCancelled([] { return true; });

    EXPECT_EQ(trainer.train(&network, samples.samples()),
              TrainingResult::CANCELLED);
    EXPECT_EQ(parameters(network), before);
}

TEST(TrainerTest, ReportsOverflow) {
    const TestSamples samples{{{1e30, 1e30}, {-1e30, 1e30}}, {{1, 0}, {0, 1}}};
    TrainingConfig config;
    config.learningRate = kMaxLearningRate;

    Network sums(networkFor(samples, {}));
    EXPECT_EQ(Trainer(config).train(&sums, samples.samples()),
              TrainingResult::DIVERGED);

    // The answers are still numbers here, but the weights are not
    Network weights(networkFor(samples, {{4, "relu"}}));
    weights.setWeights(0, std::vector<float>(8, INFINITY),
                       std::vector<float>(4, 0.0F));
    weights.setWeights(1, std::vector<float>(8, 0.0F), {0.0F, 0.0F});
    EXPECT_EQ(Trainer(config).train(&weights, samples.samples()),
              TrainingResult::DIVERGED);
}

TEST(TrainerTest, EvaluateAgreesWithPredict) {
    const TestSamples samples = manySamples();
    const Network network(networkFor(samples, {{20, "softsign"}}));

    std::size_t correct = 0;
    for (std::size_t i = 0; i < samples.inputs.size(); ++i) {
        const auto& input = samples.inputs[i];
        const auto answer = network.predict({input.begin(), input.end()});
        correct += samples.targets[i][indexOfMax(answer)] > 0.0 ? 1U : 0U;
    }

    EXPECT_EQ(evaluate(network, samples.samples()).correct, correct);
    EXPECT_DOUBLE_EQ(Evaluation().accuracy(), 0.0);
}

TEST(TrainerTest, RejectsWrongSamples) {
    const TestSamples samples = xorSamples();
    Network network(networkFor(samples, {{4, "relu"}}));
    const Trainer trainer(shortTraining());
    Samples empty = samples.samples();
    empty.count = 0;
    Samples wrongInput = samples.samples();
    wrongInput.inputSize = 3;
    Samples wrongTarget = samples.samples();
    wrongTarget.targetSize = 3;

    for (const Samples& wrong : {empty, wrongInput, wrongTarget}) {
        EXPECT_THROW(trainer.train(&network, wrong), std::invalid_argument);
        EXPECT_THROW(evaluate(network, wrong), std::invalid_argument);
    }
}
