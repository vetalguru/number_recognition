// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include "include/network.hpp"
#include "include/reference.hpp"
#include "include/testsamples.hpp"
#include "include/trainer.hpp"

class NetworkFunctionsTest
    : public ::testing::TestWithParam<std::tuple<std::string, std::string>> {
 protected:
    NetworkFunctionsTest() {
        // Two different functions in one network
        m_config = networkFor(m_samples, {{6, std::get<0>(GetParam())},
                                          {5, "tanh"}});
        m_config.loss = std::get<1>(GetParam());
    }

    const TestSamples m_samples{
        {{0.1, 0.9, -0.4}, {0.7, -0.2, 0.3}, {-0.6, 0.5, 0.8},
         {0.2, 0.4, 0.6}, {0.9, -0.8, 0.1}, {-0.3, -0.5, 0.7}},
        {{1, 0}, {0, 1}, {1, 0}, {0, 1}, {0, 1}, {1, 0}}};
    NetworkConfig m_config;
};

TEST_P(NetworkFunctionsTest, PredictsLikeReference) {
    const Network network(m_config, 7);
    const auto layers = reference::layersOf(network);

    for (const auto& input : m_samples.inputs) {
        const auto answer = network.predict({input.begin(), input.end()});
        const auto expected = reference::predict(m_config, layers, input);
        ASSERT_EQ(answer.size(), expected.size());
        for (std::size_t i = 0; i < answer.size(); ++i) {
            EXPECT_NEAR(answer[i], expected[i], 1e-6);
        }
    }
}

// One training step must go exactly against the gradient of the loss. The
// gradient is measured by moving each weight of the reference a little.
TEST_P(NetworkFunctionsTest, StepMatchesNumericGradient) {
    constexpr double step = 1e-5;
    const Network before(m_config, 7);
    Network after = before;
    TrainingConfig training;
    training.epochs = 1;
    training.learningRate = 1.0;
    training.batchSize = m_samples.inputs.size();
    Trainer trainer(training);
    double reportedLoss = 0.0;
    trainer.setOnEpoch([&](const EpochReport& aReport) {
        reportedLoss = aReport.loss;
    });

    ASSERT_EQ(trainer.train(&after, m_samples.samples()),
              TrainingResult::COMPLETED);

    auto layers = reference::layersOf(before);
    const auto newLayers = reference::layersOf(after);
    const auto loss = [&] {
        return reference::loss(m_config, layers, m_samples.inputs,
                               m_samples.targets);
    };
    EXPECT_NEAR(reportedLoss, loss(), 1e-6);

    const auto expectGradient = [&](double* aValue, double aNewValue) {
        const double old = *aValue;
        *aValue = old + step;
        const double up = loss();
        *aValue = old - step;
        const double down = loss();
        *aValue = old;
        EXPECT_NEAR(old - aNewValue, (up - down) / (2 * step), 1e-6);
    };
    for (std::size_t i = 0; i < layers.size(); ++i) {
        for (std::size_t j = 0; j < layers[i].biases.size(); ++j) {
            expectGradient(&layers[i].biases[j], newLayers[i].biases[j]);
            for (std::size_t k = 0; k < layers[i].weights[j].size(); ++k) {
                expectGradient(&layers[i].weights[j][k],
                               newLayers[i].weights[j][k]);
            }
        }
    }
}

INSTANTIATE_TEST_SUITE_P(All, NetworkFunctionsTest,
    ::testing::Combine(::testing::ValuesIn(activationNames()),
                       ::testing::ValuesIn(lossNames())));

TEST(NetworkTest, KeepsItsConfig) {
    NetworkConfig config;
    config.inputs = 3;
    config.hidden = {{5, "softsign"}, {4, "sigmoid"}};
    config.outputs = 2;
    config.loss = "squared-error";

    const NetworkConfig result = Network(config).config();

    EXPECT_EQ(result.inputs, 3U);
    EXPECT_EQ(toString(result.hidden), "5:softsign,4:logistic");
    EXPECT_EQ(result.outputs, 2U);
    EXPECT_EQ(result.loss, "squared-error");
}

TEST(NetworkTest, WorksWithoutHiddenLayers) {
    NetworkConfig config;
    config.inputs = 2;
    config.hidden.clear();
    config.outputs = 2;
    Network network(config);
    network.setWeights(0, {1.0F, 0.0F, 0.0F, 1.0F}, {0.0F, 0.0F});

    EXPECT_EQ(network.layers().size(), 1U);
    EXPECT_FLOAT_EQ(network.predict({3.0F, 3.0F})[0], 0.5F);
    EXPECT_GT(network.suggestedLearningRate(), 0.0);
}

TEST(NetworkTest, SoftmaxSurvivesLargeValues) {
    NetworkConfig config;
    config.inputs = 1;
    config.hidden.clear();
    config.outputs = 3;
    Network network(config);
    network.setWeights(0, {1000.0F, 1000.0F, -1000.0F}, {0.0F, 0.0F, 0.0F});

    EXPECT_EQ(network.predict({1.0F}), (std::vector<float>{0.5F, 0.5F, 0.0F}));
}

TEST(NetworkTest, SeedSetsTheFirstWeights) {
    const auto config = networkFor(xorSamples(), {{4, "relu"}});

    EXPECT_EQ(parameters(Network(config, 1)), parameters(Network(config, 1)));
    EXPECT_NE(parameters(Network(config, 1)), parameters(Network(config, 2)));
}

TEST(NetworkTest, SuggestsTheSmallestLearningRate) {
    const auto rate = [](const std::vector<LayerConfig>& aHidden) {
        return Network(networkFor(xorSamples(), aHidden))
            .suggestedLearningRate();
    };

    EXPECT_DOUBLE_EQ(rate({{4, "tanh"}}),
                     findActivation("tanh").learningRate());
    EXPECT_DOUBLE_EQ(rate({{4, "logistic"}, {4, "tanh"}}),
                     findActivation("tanh").learningRate());
}

TEST(NetworkTest, RejectsWrongValues) {
    Network network(networkFor(xorSamples(), {{4, "relu"}}));

    EXPECT_THROW(network.predict({1.0F}), std::invalid_argument);
    EXPECT_THROW(network.setWeights(2, {}, {}), std::out_of_range);
    EXPECT_THROW(network.setWeights(1, {1.0F}, {0.0F, 0.0F}),
                 std::invalid_argument);
    EXPECT_THROW(network.setWeights(1, std::vector<float>(8), {0.0F}),
                 std::invalid_argument);
    EXPECT_THROW(Network(networkFor(xorSamples(), {{0, "relu"}})),
                 std::invalid_argument);
    EXPECT_THROW(Network(networkFor(xorSamples(), {{4, "step"}})),
                 std::invalid_argument);
    EXPECT_THROW(findLoss("absolute"), std::invalid_argument);
}
