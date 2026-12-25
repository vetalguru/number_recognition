// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include "include/modelfile.hpp"

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <boost/json.hpp>

namespace json = boost::json;

namespace {
constexpr char kSigmoid[] = "sigmoid";

json::object toJson(const DenseLayer& aLayer) {
    json::array neurons;
    neurons.reserve(aLayer.outputs());
    for (std::size_t i = 0; i < aLayer.outputs(); ++i) {
        const float* first = aLayer.weights().data() + i * aLayer.inputs();
        json::object neuron;
        neuron["bias"] = aLayer.biases()[i];
        neuron["weights"] = json::array(first, first + aLayer.inputs());
        neurons.emplace_back(std::move(neuron));
    }

    json::object result;
    result["neurons"] = std::move(neurons);
    return result;
}

json::object toJson(const Network& aNetwork) {
    const NetworkConfig config = aNetwork.config();
    json::array architecture{config.inputs};
    json::array activations;
    for (const LayerConfig& layer : config.hidden) {
        architecture.emplace_back(layer.size);
        activations.emplace_back(layer.activation);
    }
    architecture.emplace_back(config.outputs);

    json::array layers;
    for (const DenseLayer& layer : aNetwork.layers()) {
        layers.emplace_back(toJson(layer));
    }

    json::object result;
    result["architecture"] = std::move(architecture);
    result["activations"] = std::move(activations);
    result["loss"] = config.loss;
    result["layers"] = std::move(layers);
    return result;
}

const json::value& field(const json::value& aValue, const char* aName) {
    const json::object* object = aValue.if_object();
    const json::value* result =
        object == nullptr ? nullptr : object->if_contains(aName);
    if (result == nullptr) {
        throw std::runtime_error(std::string("no field \"") + aName + "\"");
    }
    return *result;
}

const json::array& arrayField(const json::value& aValue, const char* aName) {
    const json::array* result = field(aValue, aName).if_array();
    if (result == nullptr) {
        throw std::runtime_error(
            std::string("field \"") + aName + "\" is not an array");
    }
    return *result;
}

float toNumber(const json::value& aValue) {
    if (!aValue.is_number()) {
        throw std::runtime_error("a weight is not a number");
    }
    const auto result = static_cast<float>(aValue.to_number<double>());
    if (!std::isfinite(result)) {
        throw std::runtime_error("a weight is too large");
    }
    return result;
}

std::string toText(const json::value& aValue) {
    const json::string* result = aValue.if_string();
    if (result == nullptr) {
        throw std::runtime_error("the name of a function is not a string");
    }
    return std::string(*result);
}

// Sets the functions of the network whose sizes are already known
void readFunctions(const json::value& aModel, NetworkConfig* aConfig) {
    if (aModel.as_object().contains("activations")) {
        const json::array& names = arrayField(aModel, "activations");
        if (names.size() != aConfig->hidden.size()) {
            throw std::runtime_error("wrong number of activation functions");
        }
        for (std::size_t i = 0; i < names.size(); ++i) {
            aConfig->hidden[i].activation = toText(names[i]);
        }
        aConfig->loss = toText(field(aModel, "loss"));
        return;
    }

    std::string hidden = kSigmoid;
    std::string output = kSigmoid;
    if (aModel.as_object().contains("activation")) {
        const json::value& names = field(aModel, "activation");
        hidden = toText(field(names, "hidden"));
        output = toText(field(names, "output"));
    }
    for (LayerConfig& layer : aConfig->hidden) {
        layer.activation = hidden;
    }
    if (output != kSigmoid && output != "softmax") {
        throw std::runtime_error("unknown function of the output layer");
    }
    aConfig->loss = output == kSigmoid ? "squared-error" : "cross-entropy";
}

// Compares the declared sizes with the real ones before the network takes
// memory for them
std::vector<std::size_t> readArchitecture(const json::value& aModel) {
    const json::array& sizes = arrayField(aModel, "architecture");
    const json::array& layers = arrayField(aModel, "layers");
    if (sizes.size() < 2 || layers.size() != sizes.size() - 1) {
        throw std::runtime_error("wrong number of layers");
    }

    std::vector<std::size_t> result;
    for (const json::value& size : sizes) {
        const std::int64_t* number = size.if_int64();
        if (number == nullptr || *number <= 0) {
            throw std::runtime_error("wrong layer size");
        }
        result.push_back(static_cast<std::size_t>(*number));
    }

    for (std::size_t i = 0; i < layers.size(); ++i) {
        const json::array& neurons = arrayField(layers[i], "neurons");
        if (neurons.size() != result[i + 1]) {
            throw std::runtime_error("wrong number of neurons in layer " +
                                     std::to_string(i + 1));
        }
        for (const json::value& neuron : neurons) {
            if (arrayField(neuron, "weights").size() != result[i]) {
                throw std::runtime_error("wrong number of weights in layer " +
                                         std::to_string(i + 1));
            }
        }
    }
    return result;
}

Network fromJson(const json::value& aModel) {
    const std::vector<std::size_t> sizes = readArchitecture(aModel);
    NetworkConfig config;
    config.inputs = sizes.front();
    config.hidden.clear();
    for (std::size_t i = 1; i + 1 < sizes.size(); ++i) {
        config.hidden.push_back({sizes[i], kSigmoid});
    }
    config.outputs = sizes.back();
    readFunctions(aModel, &config);
    Network network(config);

    const json::array& layers = arrayField(aModel, "layers");
    for (std::size_t i = 0; i < layers.size(); ++i) {
        std::vector<float> weights;
        weights.reserve(sizes[i] * sizes[i + 1]);
        std::vector<float> biases;
        biases.reserve(sizes[i + 1]);
        for (const json::value& neuron : arrayField(layers[i], "neurons")) {
            for (const json::value& weight : arrayField(neuron, "weights")) {
                weights.push_back(toNumber(weight));
            }
            biases.push_back(toNumber(field(neuron, "bias")));
        }
        network.setWeights(i, std::move(weights), std::move(biases));
    }
    return network;
}
}  // namespace

void modelfile::save(const std::string& aFileName,
                     const Network& aNetwork) {
    std::ofstream file(aFileName);
    if (!file.is_open()) {
        throw std::runtime_error("Unable to create file " + aFileName);
    }
    file << json::serialize(toJson(aNetwork)) << '\n';
    file.close();
    if (!file) {
        throw std::runtime_error("Unable to write to file " + aFileName);
    }
}

Network modelfile::load(const std::string& aFileName) {
    std::ifstream file(aFileName);
    if (!file.is_open()) {
        throw std::runtime_error("Unable to open file " + aFileName);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();

    try {
        return fromJson(json::parse(buffer.str()));
    } catch (const std::exception& e) {
        throw std::runtime_error("Wrong model file " + aFileName + ": " +
                                 e.what());
    }
}
