// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "include/modelfile.hpp"
#include "include/testfiles.hpp"

class ModelFileTest : public TempDirTest {};

TEST_F(ModelFileTest, KeepsTheNetwork) {
    using Function = Neuron::ActivationFunction;
    using Output = Perceptron::Output;
    const std::vector<double> input{0.3, -0.7, 0.9};
    for (const auto hidden : {Function::SIGMOID, Function::RELU}) {
        for (const auto output : {Output::SIGMOID, Output::SOFTMAX}) {
            const Perceptron network({3, 5, 4, 2}, hidden, output, 3);

            modelfile::save(path("model.json"), network);
            const Perceptron loaded = modelfile::load(path("model.json"));

            EXPECT_EQ(loaded.architecture(), network.architecture());
            EXPECT_EQ(loaded.hiddenFunction(), hidden);
            EXPECT_EQ(loaded.output(), output);
            const auto expected = network.predict(input);
            const auto actual = loaded.predict(input);
            for (std::size_t i = 0; i < expected.size(); ++i) {
                EXPECT_NEAR(actual[i], expected[i], 1e-14);
            }
        }
    }
}

// Versions up to 0.6 didn't write the activation, it was always the sigmoid
TEST_F(ModelFileTest, LoadsOldFiles) {
    const auto file = write("old.json", R"({"architecture":[2,1,1],"layers":[
        {"neurons":[{"bias":0.5E0,"weights":[1E0,-2E0]}]},
        {"neurons":[{"bias":-1E0,"weights":[3E0]}]}]})");

    const Perceptron network = modelfile::load(file);

    const auto sigmoid = [](double x) { return 1.0 / (1.0 + std::exp(-x)); };
    EXPECT_NEAR(network.predict({0.4, 0.1})[0],
                sigmoid(-1.0 + 3.0 * sigmoid(0.5 + 0.4 - 0.2)), 1e-15);
}

TEST_F(ModelFileTest, ReportsMissingFiles) {
    EXPECT_THROW(modelfile::load(path("missing.json")), std::runtime_error);
    EXPECT_THROW(modelfile::save(path("missing/model.json"),
                                 Perceptron({1, 1})), std::runtime_error);
}

TEST_F(ModelFileTest, ReportsFullDisk) {
    if (!std::filesystem::exists("/dev/full")) {
        GTEST_SKIP() << "There is no /dev/full";
    }
    EXPECT_THROW(modelfile::save("/dev/full", Perceptron({1, 1})),
                 std::runtime_error);
}

class WrongModelFileTest : public TempDirTest,
                           public ::testing::WithParamInterface<const char*> {
};

TEST_P(WrongModelFileTest, IsRejected) {
    const auto file = write("wrong.json", GetParam());

    EXPECT_THROW(modelfile::load(file), std::runtime_error);
}

INSTANTIATE_TEST_SUITE_P(Texts, WrongModelFileTest, ::testing::Values(
    "", "not json", "[]", "{}",
    R"({"architecture":[1,1]})",
    R"({"architecture":1,"layers":[]})",
    R"({"architecture":[],"layers":[]})",
    R"({"architecture":[1],"layers":[]})",
    R"({"architecture":[1,1],"layers":[]})",
    R"({"architecture":[1,-1],"layers":[{"neurons":[]}]})",
    R"({"architecture":[1,"a"],"layers":[{"neurons":[]}]})",
    // Would take all the memory
    R"({"architecture":[1000000000000,1000000000000],
        "layers":[{"neurons":[]}]})",
    R"({"architecture":[1,1],"layers":[5]})",
    R"({"architecture":[1,1],"layers":[{"neurons":[5]}]})",
    // The first version left random weights in these two cases
    R"({"architecture":[1,2],"layers":[
        {"neurons":[{"bias":0,"weights":[1]}]}]})",
    R"({"architecture":[2,1],"layers":[
        {"neurons":[{"bias":0,"weights":[1]}]}]})",
    R"({"architecture":[1,1],"layers":[{"neurons":[{"weights":[1]}]}]})",
    R"({"architecture":[1,1],"layers":[
        {"neurons":[{"bias":0,"weights":["a"]}]}]})",
    R"({"architecture":[1,1],"layers":[
        {"neurons":[{"bias":1e999,"weights":[1]}]}]})",
    R"({"architecture":[1,1],"activation":{"hidden":"relu"},
        "layers":[{"neurons":[{"bias":0,"weights":[1]}]}]})",
    R"({"architecture":[1,1],"activation":{"hidden":"tanh",
        "output":"softmax"},
        "layers":[{"neurons":[{"bias":0,"weights":[1]}]}]})",
    R"({"architecture":[1,1],"activation":{"hidden":"relu","output":1},
        "layers":[{"neurons":[{"bias":0,"weights":[1]}]}]})"));
