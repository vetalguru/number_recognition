// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>  // NOLINT(build/c++17)
#include <stdexcept>
#include <string>

#include "include/config.hpp"
#include "include/network.hpp"
#include "include/testfiles.hpp"

TEST(LayersTest, Parses) {
    EXPECT_EQ(toString(parseLayers("256", "tanh")), "256:tanh");
    EXPECT_EQ(toString(parseLayers("256:softsign,64", "relu")),
              "256:softsign,64:relu");
    EXPECT_EQ(toString({}), "");
}

TEST(LayersTest, RejectsWrongText) {
    for (const char* text : {"", ",", "8,", "8;7", "a", "0", "-5", "8:", "8:a",
                             "8:relu:tanh", "8 ", "100001",
                             "99999999999999999999"}) {
        EXPECT_THROW(parseLayers(text, "relu"), std::invalid_argument) << text;
    }
    EXPECT_THROW(parseLayers("8", "step"), std::invalid_argument);
}

TEST(CheckTest, DefaultsAreRight) {
    EXPECT_NO_THROW(check(NetworkConfig()));
    EXPECT_NO_THROW(check(TrainingConfig()));
}

TEST(CheckTest, RejectsWrongTraining) {
    const auto expectWrong = [](auto TrainingConfig::* aField, auto aValue) {
        TrainingConfig config;
        config.*aField = aValue;
        EXPECT_THROW(check(config), std::invalid_argument) << aValue;
    };

    expectWrong(&TrainingConfig::epochs, 0);
    expectWrong(&TrainingConfig::epochs, kMaxEpochs + 1);
    expectWrong(&TrainingConfig::learningRate, -0.1);
    expectWrong(&TrainingConfig::learningRate, 10.5);
    expectWrong(&TrainingConfig::learningRate, std::nan(""));
    expectWrong(&TrainingConfig::batchSize, 0);
    expectWrong(&TrainingConfig::batchSize, 10'001);
    expectWrong(&TrainingConfig::threads, 1025);
}

TEST(CheckTest, RejectsWrongAugmentation) {
    EXPECT_NO_THROW(check(AugmentationConfig()));
    EXPECT_TRUE(AugmentationConfig().isEnabled());
    EXPECT_NO_THROW(check(AugmentationConfig::none()));
    EXPECT_FALSE(AugmentationConfig::none().isEnabled());

    EXPECT_THROW(check(AugmentationConfig{-1.0, 0.0, 0.0}),
                 std::invalid_argument);
    EXPECT_THROW(check(AugmentationConfig{181.0, 0.0, 0.0}),
                 std::invalid_argument);
    EXPECT_THROW(check(AugmentationConfig{0.0, std::nan(""), 0.0}),
                 std::invalid_argument);
    EXPECT_THROW(check(AugmentationConfig{0.0, 0.0, 1.0}),
                 std::invalid_argument);
}

class ConfigFileTest : public TempDirTest {
 protected:
    Config load(const std::string& aText) const {
        return loadConfig(write("config.json", aText));
    }
};

TEST_F(ConfigFileTest, ReadsAllFields) {
    const Config config = load(R"({
        "network": {
            "hidden": [{"size": 30, "activation": "tanh"}, {"size": 20}],
            "loss": "squared-error"},
        "training": {"epochs": 3, "learning_rate": 0.25, "batch_size": 8,
                     "seed": 5, "threads": 2},
        "augmentation": {"rotation": 20, "shift": 0, "scale": 0.5}})");

    EXPECT_EQ(toString(config.network.hidden), "30:tanh,20:relu");
    EXPECT_EQ(config.network.loss, "squared-error");
    EXPECT_EQ(config.training.epochs, 3);
    EXPECT_DOUBLE_EQ(config.training.learningRate, 0.25);
    EXPECT_EQ(config.training.batchSize, 8U);
    EXPECT_EQ(config.training.seed, 5U);
    EXPECT_EQ(config.training.threads, 2U);
    EXPECT_DOUBLE_EQ(config.augmentation.rotation, 20.0);
    EXPECT_DOUBLE_EQ(config.augmentation.shift, 0.0);
    EXPECT_DOUBLE_EQ(config.augmentation.scale, 0.5);
}

TEST_F(ConfigFileTest, FieldsAreOptional) {
    const Config config = load(R"({"training": {"learning_rate": 1}})");

    EXPECT_EQ(toString(config.network.hidden),
              toString(NetworkConfig().hidden));
    EXPECT_EQ(config.training.epochs, TrainingConfig().epochs);
    EXPECT_DOUBLE_EQ(config.training.learningRate, 1.0);
    EXPECT_TRUE(load(R"({"network": {"hidden": []}})").network.hidden.empty());
}

TEST_F(ConfigFileTest, RejectsWrongFiles) {
    for (const char* text : {
            "", "[]", "{", R"({"net": {}})", R"({"network": 5})",
            R"({"network": {"hiden": []}})", R"({"network": {"hidden": 5}})",
            R"({"network": {"hidden": [256]}})",
            R"({"network": {"hidden": [{"activation": "tanh"}]}})",
            R"({"network": {"hidden": [{"size": -1}]}})",
            R"({"network": {"hidden": [{"size": 1.5}]}})",
            R"({"network": {"hidden": [{"size": 5, "activation": "x"}]}})",
            R"({"network": {"loss": 1}})", R"({"network": {"loss": "x"}})",
            R"({"training": {"epochs": "many"}})",
            R"({"training": {"epochs": 0}})",
            R"({"training": {"seed": -1}})",
            R"({"augmentation": {"rotation": -1}})",
            R"({"augmentation": {"skew": 1}})"}) {
        EXPECT_THROW(load(text), std::runtime_error) << text;
    }
    EXPECT_THROW(loadConfig(path("missing.json")), std::runtime_error);
}

// The files that come with the project
TEST(ConfigExamplesTest, Load) {
    int count = 0;
    for (const auto& file :
            std::filesystem::directory_iterator(CONFIG_DIR)) {
        EXPECT_NO_THROW(Network(loadConfig(file.path().string()).network))
            << file.path();
        ++count;
    }
    EXPECT_GE(count, 3);
}
