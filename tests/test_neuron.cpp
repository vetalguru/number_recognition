// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <climits>
#include <stdexcept>
#include <vector>

#include "include/neuron.hpp"


TEST(NeuronTest, Inititalization) {
    constexpr std::size_t inputs = 3;
    constexpr double expected = 0.0;

    Neuron neuron(inputs, Neuron::ActivationFunction::SIGMOID);

    EXPECT_EQ(neuron.cweights().size(), inputs);
    for (size_t i = 0; i < inputs; ++i) {
        EXPECT_DOUBLE_EQ(neuron.weight(i), expected);
    }
    EXPECT_DOUBLE_EQ(neuron.bias(), expected);
}

TEST(NeuronTest, SetBias) {
    constexpr std::size_t inputs = 2;
    constexpr double expected = 42.0;

    Neuron neuron(inputs, Neuron::ActivationFunction::SIGMOID);
    neuron.setBias(expected);

    EXPECT_DOUBLE_EQ(neuron.bias(), expected);
}

TEST(NeuronTest, SetWeights) {
    constexpr std::size_t input = 3;
    constexpr double expected = 42.0;

    Neuron neuron(input, Neuron::ActivationFunction::SIGMOID);
    // Set weights
    for (size_t i = 0; i < input; ++i) {
        neuron.setWeight(i, expected);
    }

    // Check weights
    for (size_t i = 0; i < input; ++i) {
        EXPECT_DOUBLE_EQ(neuron.weight(i), expected);
    }
}

TEST(NeuronTest, SetWeight_OutOfRange) {
    constexpr std::size_t input = 3;
    constexpr double expected = 0.0;
    constexpr double outOfRangeValue = 42.0;

    Neuron neuron(input, Neuron::ActivationFunction::SIGMOID);
    neuron.setWeight(static_cast<size_t>(INT_MAX), outOfRangeValue);

    EXPECT_DOUBLE_EQ(neuron.weight(static_cast<size_t>(INT_MAX)), expected);
}

TEST(NeuronTest, SetWeight) {
    constexpr std::size_t inputs = 3;
    Neuron neuron(inputs, Neuron::ActivationFunction::SIGMOID);

    // Set weights
    for (size_t i = 0; i < inputs; ++i) {
        neuron.setWeight(i, static_cast<double>(i));
    }

    // Check method weight()
    for (size_t i = 0; i < inputs; ++i) {
        EXPECT_DOUBLE_EQ(static_cast<double>(i), neuron.weight(i));
    }

    // Check method weights()
    std::vector<double>& weights = neuron.weights();
    EXPECT_EQ(inputs, weights.size());
    for (size_t i = 0; i < inputs; ++i) {
        EXPECT_DOUBLE_EQ(static_cast<double>(i), weights[i]);
    }

    // Check method const weights()
    const std::vector<double>& cweights = neuron.cweights();
    EXPECT_EQ(inputs, cweights.size());
    for (size_t i = 0; i < inputs; ++i) {
        EXPECT_DOUBLE_EQ(static_cast<double>(i), cweights[i]);
    }
}

TEST(NeuronTest, Sigmoid) {
    const Neuron neuron(1, Neuron::ActivationFunction::SIGMOID);

    EXPECT_DOUBLE_EQ(neuron.activate(0.0), 0.5);
    EXPECT_NEAR(neuron.activate(2.0), 0.880797, 1e-6);
    EXPECT_NEAR(neuron.activate(-1000.0), 0.0, 1e-12);
    EXPECT_NEAR(neuron.activate(1000.0), 1.0, 1e-12);
}

TEST(NeuronTest, Relu) {
    const Neuron neuron(1, Neuron::ActivationFunction::RELU);

    EXPECT_DOUBLE_EQ(neuron.activate(-3.0), 0.0);
    EXPECT_DOUBLE_EQ(neuron.activate(3.0), 3.0);
}

TEST(NeuronTest, Output) {
    Neuron neuron(2, Neuron::ActivationFunction::LINEAR);
    neuron.setWeight(0, 2.0);
    neuron.setWeight(1, -1.0);
    neuron.setBias(0.5);

    EXPECT_DOUBLE_EQ(neuron.output({3.0, 4.0}), 2.5);
}

TEST(NeuronTest, Output_WrongInputSize) {
    const Neuron neuron(2, Neuron::ActivationFunction::LINEAR);

    EXPECT_THROW(neuron.output({1.0}), std::invalid_argument);
}

// The first version of the training applied the sigmoid twice here
TEST(NeuronTest, DerivativeMatchesNumericOne) {
    constexpr double step = 1e-6;
    for (const auto function : {Neuron::ActivationFunction::SIGMOID,
                                Neuron::ActivationFunction::RELU,
                                Neuron::ActivationFunction::LINEAR}) {
        const Neuron neuron(1, function);
        EXPECT_EQ(neuron.function(), function);
        for (const double x : {-3.0, -0.7, 0.4, 2.5}) {
            const double expected = (neuron.activate(x + step) -
                neuron.activate(x - step)) / (2 * step);
            EXPECT_NEAR(neuron.derivativeFromOutput(neuron.activate(x)),
                        expected, 1e-8);
        }
    }
}
