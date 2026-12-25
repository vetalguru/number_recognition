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
    for (const std::string& loss : lossNames()) {
        NetworkConfig config;
        config.inputs = 3;
        config.hidden = {{5, "softsign"}, {4, "hard-sigmoid"}};
        config.outputs = 2;
        config.loss = loss;
        const Network network(config, 3);

        modelfile::save(path("model.json"), network);
        const Network loaded = modelfile::load(path("model.json"));

        EXPECT_EQ(toString(loaded.config().hidden),
                  toString(config.hidden));
        EXPECT_EQ(loaded.config().loss, loss);
        const std::vector<float> input{0.3F, -0.7F, 0.9F};
        EXPECT_EQ(loaded.predict(input), network.predict(input));
    }
}

TEST_F(ModelFileTest, KeepsNetworkWithoutHiddenLayers) {
    NetworkConfig config;
    config.hidden.clear();

    modelfile::save(path("model.json"), Network(config));

    EXPECT_TRUE(
        modelfile::load(path("model.json")).config().hidden.empty());
}

// Versions up to 0.6 didn't write the activation, it was always the sigmoid
TEST_F(ModelFileTest, LoadsOldFiles) {
    const auto file = write("old.json", R"({"architecture":[2,1,1],"layers":[
        {"neurons":[{"bias":0.5E0,"weights":[1E0,-2E0]}]},
        {"neurons":[{"bias":-1E0,"weights":[3E0]}]}]})");

    const Network network = modelfile::load(file);

    const auto sigmoid = [](double x) { return 1.0 / (1.0 + std::exp(-x)); };
    EXPECT_NEAR(network.predict({0.4F, 0.1F})[0],
                sigmoid(-1.0 + 3.0 * sigmoid(0.5 + 0.4 - 0.2)), 1e-6);
    EXPECT_EQ(network.config().loss, "squared-error");
}

// Version 0.7 wrote one function for all hidden layers
TEST_F(ModelFileTest, LoadsFilesOfVersion07) {
    const auto load = [this](const std::string& aFunctions) {
        const auto file = write("old.json", R"({"architecture":[1,1,1,1],
            "activation":)" + aFunctions + R"(,"layers":[
            {"neurons":[{"bias":1,"weights":[1]}]},
            {"neurons":[{"bias":1,"weights":[1]}]},
            {"neurons":[{"bias":1,"weights":[1]}]}]})");
        return modelfile::load(file).config();
    };

    const auto relu = load(R"({"hidden":"relu","output":"softmax"})");
    EXPECT_EQ(toString(relu.hidden), "1:relu,1:relu");
    EXPECT_EQ(relu.loss, "cross-entropy");
    const auto sigmoid = load(R"({"hidden":"sigmoid","output":"sigmoid"})");
    EXPECT_EQ(toString(sigmoid.hidden), "1:logistic,1:logistic");
    EXPECT_EQ(sigmoid.loss, "squared-error");
}

TEST_F(ModelFileTest, ReportsMissingFiles) {
    EXPECT_THROW(modelfile::load(path("missing.json")), std::runtime_error);
    EXPECT_THROW(modelfile::save(path("missing/model.json"),
                                 Network(NetworkConfig())),
                 std::runtime_error);
}

TEST_F(ModelFileTest, ReportsFullDisk) {
    if (!std::filesystem::exists("/dev/full")) {
        GTEST_SKIP() << "There is no /dev/full";
    }
    EXPECT_THROW(modelfile::save("/dev/full", Network(NetworkConfig())),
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
    R"({"architecture":[1,1],"activation":{"hidden":"relu",
        "output":"tanh"},
        "layers":[{"neurons":[{"bias":0,"weights":[1]}]}]})",
    R"({"architecture":[1,1],"activations":["relu"],"loss":"cross-entropy",
        "layers":[{"neurons":[{"bias":0,"weights":[1]}]}]})",
    R"({"architecture":[1,1],"activations":[],"loss":"none",
        "layers":[{"neurons":[{"bias":0,"weights":[1]}]}]})",
    R"({"architecture":[1,1,1],"activations":["step"],
        "loss":"cross-entropy",
        "layers":[{"neurons":[{"bias":0,"weights":[1]}]},
                  {"neurons":[{"bias":0,"weights":[1]}]}]})",
    R"({"architecture":[1,1],"activation":{"hidden":"relu","output":1},
        "layers":[{"neurons":[{"bias":0,"weights":[1]}]}]})"));
