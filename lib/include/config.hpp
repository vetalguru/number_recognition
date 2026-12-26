// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_CONFIG_HPP_
#define LIB_INCLUDE_CONFIG_HPP_

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

constexpr int kMaxEpochs = 1000;
constexpr double kMaxLearningRate = 10.0;

struct LayerConfig {
    std::size_t size = 0;
    std::string activation = "relu";
};

// The default values here and below were picked on 10,000 images
// set aside from the MNIST training set
struct NetworkConfig {
    std::size_t inputs = 784;
    std::vector<LayerConfig> hidden{{256, "relu"}, {128, "relu"}};
    std::size_t outputs = 10;
    std::string loss = "cross-entropy";
};

struct TrainingConfig {
    int epochs = 30;
    // 0 is the one that suits the activation functions of the network
    double learningRate = 0.0;
    std::size_t batchSize = 32;
    // The same seed gives the same model
    std::uint32_t seed = 1;
    // 0 is one for each CPU. The model does not depend on it.
    unsigned threads = 0;
};

// How much the images change at random during the training
struct AugmentationConfig {
    double rotation = 15.0;  // Up to so many degrees to each side
    double shift = 1.0;      // Up to so many pixels to each side
    double scale = 0.15;     // Up to this part of the size, 0.1 is 10%

    // Does not change the images
    static AugmentationConfig none();
    bool isEnabled() const noexcept;
};

struct Config {
    NetworkConfig network;
    TrainingConfig training;
    AugmentationConfig augmentation;
};

// Throws std::invalid_argument with a readable text if a value is wrong
void check(const NetworkConfig& aConfig);
void check(const TrainingConfig& aConfig);
void check(const AugmentationConfig& aConfig);

// Reads a list like "256:tanh,128:softsign,64". Layers without a function get
// the default one. Throws std::invalid_argument.
std::vector<LayerConfig> parseLayers(const std::string& aText,
                                     const std::string& aDefaultActivation);
// The other way round
std::string toString(const std::vector<LayerConfig>& aLayers);

// Settings from a JSON file. All fields are optional, unknown ones are errors:
//
//   {
//     "network": {
//       "hidden": [{"size": 256, "activation": "tanh"}],
//       "loss": "cross-entropy"
//     },
//     "training": {
//       "epochs": 30, "learning_rate": 0.2, "batch_size": 32, "seed": 1
//     },
//     "augmentation": {"rotation": 15, "shift": 1, "scale": 0.15}
//   }
//
// Throws std::runtime_error with a readable text.
Config loadConfig(const std::string& aFileName);

#endif  // LIB_INCLUDE_CONFIG_HPP_
