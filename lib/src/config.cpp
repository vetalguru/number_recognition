// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include "include/config.hpp"

#include <charconv>
#include <cmath>
#include <fstream>
#include <functional>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include <boost/json.hpp>

#include "include/activation.hpp"
#include "include/loss.hpp"

namespace json = boost::json;

namespace {
constexpr std::size_t kMaxLayerSize = 100'000;
constexpr std::size_t kMaxBatchSize = 10'000;
constexpr unsigned kMaxThreads = 1024;
constexpr double kMaxRotation = 180.0;
constexpr double kMaxShift = 100.0;
constexpr double kMaxScale = 0.9;

void checkLayerSize(std::size_t aSize) {
    if (aSize < 1 || aSize > kMaxLayerSize) {
        throw std::invalid_argument("The size of a layer must be from 1 to " +
                                    std::to_string(kMaxLayerSize));
    }
}

LayerConfig parseLayer(const std::string& aText,
                       const std::string& aDefaultActivation) {
    LayerConfig result{0, aDefaultActivation};
    const std::size_t colon = aText.find(':');
    const std::string size = aText.substr(0, colon);
    const char* const end = size.data() + size.size();
    const auto [next, error] = std::from_chars(size.data(), end, result.size);
    if (error != std::errc() || next != end) {
        throw std::invalid_argument("Wrong layer \"" + aText + "\"");
    }
    if (colon != std::string::npos) {
        result.activation = aText.substr(colon + 1);
    }
    checkLayerSize(result.size);
    findActivation(result.activation);
    return result;
}

using Reader = std::function<void(const json::value&)>;

[[noreturn]] void reportUnknownField(const std::string& aName,
                                     const std::string& aWhere) {
    throw std::runtime_error("unknown field \"" + aName + "\" in " + aWhere);
}

// Calls the reader of each field that the object has
void readFields(const json::value& aValue, const std::string& aWhere,
                const std::map<std::string, Reader>& aReaders) {
    const json::object* object = aValue.if_object();
    if (object == nullptr) {
        throw std::runtime_error(aWhere + " is not an object");
    }
    for (const auto& field : *object) {
        const std::string name(field.key());
        const auto reader = aReaders.find(name);
        if (reader == aReaders.end()) {
            reportUnknownField(name, aWhere);
        }
        try {
            reader->second(field.value());
        } catch (const boost::system::system_error&) {
            throw std::runtime_error("wrong value of \"" + name + "\"");
        }
    }
}

template <typename T>
Reader number(T* aTo) {
    // Fails on fractions and on numbers that don't fit
    return [aTo](const json::value& aValue) {
        *aTo = aValue.to_number<T>();
    };
}

Reader text(std::string* aTo) {
    return [aTo](const json::value& aValue) {
        *aTo = json::value_to<std::string>(aValue);
    };
}

std::vector<LayerConfig> readLayers(const json::value& aValue) {
    std::vector<LayerConfig> result;
    for (const json::value& item : aValue.as_array()) {
        LayerConfig& layer = result.emplace_back();
        readFields(item, "a layer", {
            {"size", number(&layer.size)},
            {"activation", text(&layer.activation)}});
    }
    return result;
}

Config readConfig(const json::value& aValue) {
    Config result;
    NetworkConfig& network = result.network;
    TrainingConfig& training = result.training;
    AugmentationConfig& augmentation = result.augmentation;
    readFields(aValue, "the file", {
        {"network", [&](const json::value& aNetwork) {
            readFields(aNetwork, "\"network\"", {
                {"hidden", [&](const json::value& aLayers) {
                    network.hidden = readLayers(aLayers);
                }},
                {"loss", text(&network.loss)}});
        }},
        {"training", [&](const json::value& aTraining) {
            readFields(aTraining, "\"training\"", {
                {"epochs", number(&training.epochs)},
                {"learning_rate", number(&training.learningRate)},
                {"batch_size", number(&training.batchSize)},
                {"seed", number(&training.seed)},
                {"threads", number(&training.threads)}});
        }},
        {"augmentation", [&](const json::value& aAugmentation) {
            readFields(aAugmentation, "\"augmentation\"", {
                {"rotation", number(&augmentation.rotation)},
                {"shift", number(&augmentation.shift)},
                {"scale", number(&augmentation.scale)}});
        }}});
    check(network);
    check(training);
    check(augmentation);
    return result;
}
}  // namespace

void check(const NetworkConfig& aConfig) {
    checkLayerSize(aConfig.inputs);
    checkLayerSize(aConfig.outputs);
    for (const LayerConfig& layer : aConfig.hidden) {
        checkLayerSize(layer.size);
        findActivation(layer.activation);
    }
    findLoss(aConfig.loss);
}

void check(const TrainingConfig& aConfig) {
    if (aConfig.epochs < 1 || aConfig.epochs > kMaxEpochs) {
        throw std::invalid_argument("The number of epochs must be from 1 to " +
                                    std::to_string(kMaxEpochs));
    }
    if (!(aConfig.learningRate >= 0.0 &&
          aConfig.learningRate <= kMaxLearningRate)) {
        throw std::invalid_argument(
            "The learning rate must be from 0 to 10");
    }
    if (aConfig.batchSize < 1 || aConfig.batchSize > kMaxBatchSize) {
        throw std::invalid_argument("The size of a batch must be from 1 to " +
                                    std::to_string(kMaxBatchSize));
    }
    if (aConfig.threads > kMaxThreads) {
        throw std::invalid_argument("The number of threads must be up to " +
                                    std::to_string(kMaxThreads));
    }
}

void check(const AugmentationConfig& aConfig) {
    const auto checkRange = [](double aValue, double aMax, const char* aName) {
        if (!(aValue >= 0.0 && aValue <= aMax)) {
            std::ostringstream message;
            message << aName << " of the images must be from 0 to " << aMax;
            throw std::invalid_argument(message.str());
        }
    };
    checkRange(aConfig.rotation, kMaxRotation, "The rotation");
    checkRange(aConfig.shift, kMaxShift, "The shift");
    checkRange(aConfig.scale, kMaxScale, "The change of the scale");
}

AugmentationConfig AugmentationConfig::none() {
    return {0.0, 0.0, 0.0};
}

bool AugmentationConfig::isEnabled() const noexcept {
    return rotation > 0.0 || shift > 0.0 || scale > 0.0;
}

std::vector<LayerConfig> parseLayers(const std::string& aText,
                                     const std::string& aDefaultActivation) {
    std::vector<LayerConfig> result;
    std::size_t begin = 0;
    while (true) {
        const std::size_t comma = aText.find(',', begin);
        result.push_back(parseLayer(aText.substr(begin, comma - begin),
                                    aDefaultActivation));
        if (comma == std::string::npos) {
            return result;
        }
        begin = comma + 1;
    }
}

std::string toString(const std::vector<LayerConfig>& aLayers) {
    std::string result;
    for (const LayerConfig& layer : aLayers) {
        result += (result.empty() ? "" : ",") + std::to_string(layer.size) +
                  ":" + layer.activation;
    }
    return result;
}

Config loadConfig(const std::string& aFileName) {
    std::ifstream file(aFileName);
    if (!file.is_open()) {
        throw std::runtime_error("Unable to open file " + aFileName);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();

    try {
        return readConfig(json::parse(buffer.str()));
    } catch (const std::exception& e) {
        throw std::runtime_error("Wrong settings in file " + aFileName + ": " +
                                 e.what());
    }
}
