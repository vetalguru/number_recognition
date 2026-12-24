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
constexpr char kRelu[] = "relu";
constexpr char kSoftmax[] = "softmax";

json::object toJson(const Neuron& aNeuron) {
    json::array weights;
    weights.reserve(aNeuron.cweights().size());
    for (const double weight : aNeuron.cweights()) {
        weights.emplace_back(weight);
    }

    json::object result;
    result["bias"] = aNeuron.bias();
    result["weights"] = std::move(weights);
    return result;
}

json::object toJson(const Perceptron& aNetwork) {
    json::array architecture;
    for (const std::size_t size : aNetwork.architecture()) {
        architecture.emplace_back(size);
    }

    json::object activation;
    activation["hidden"] =
        aNetwork.hiddenFunction() == Neuron::ActivationFunction::RELU
            ? kRelu : kSigmoid;
    activation["output"] =
        aNetwork.output() == Perceptron::Output::SOFTMAX ? kSoftmax : kSigmoid;

    json::array layers;
    for (const auto& layer : aNetwork.layers()) {
        json::array neurons;
        neurons.reserve(layer.size());
        for (const auto& neuron : layer) {
            neurons.emplace_back(toJson(neuron));
        }
        layers.emplace_back(json::object{{"neurons", std::move(neurons)}});
    }

    json::object result;
    result["architecture"] = std::move(architecture);
    result["activation"] = std::move(activation);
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

double toNumber(const json::value& aValue) {
    if (!aValue.is_number()) {
        throw std::runtime_error("a weight is not a number");
    }
    const auto result = aValue.to_number<double>();
    if (!std::isfinite(result)) {
        throw std::runtime_error("a weight is too large");
    }
    return result;
}

std::string functionName(const json::value& aModel, const char* aLayer) {
    if (!aModel.as_object().contains("activation")) {
        return kSigmoid;
    }
    const json::value& name = field(field(aModel, "activation"), aLayer);
    return name.is_string() ? std::string(name.as_string()) : std::string();
}

Neuron::ActivationFunction readHidden(const json::value& aModel) {
    const std::string name = functionName(aModel, "hidden");
    if (name == kSigmoid) {
        return Neuron::ActivationFunction::SIGMOID;
    }
    if (name == kRelu) {
        return Neuron::ActivationFunction::RELU;
    }
    throw std::runtime_error("unknown activation of the hidden layers");
}

Perceptron::Output readOutput(const json::value& aModel) {
    const std::string name = functionName(aModel, "output");
    if (name == kSigmoid) {
        return Perceptron::Output::SIGMOID;
    }
    if (name == kSoftmax) {
        return Perceptron::Output::SOFTMAX;
    }
    throw std::runtime_error("unknown activation of the output layer");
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

Perceptron fromJson(const json::value& aModel) {
    const std::vector<std::size_t> architecture = readArchitecture(aModel);
    Perceptron network(architecture, readHidden(aModel), readOutput(aModel));

    const json::array& layers = arrayField(aModel, "layers");
    for (std::size_t i = 0; i < layers.size(); ++i) {
        const json::array& neurons = arrayField(layers[i], "neurons");
        for (std::size_t j = 0; j < neurons.size(); ++j) {
            std::vector<double> weights;
            weights.reserve(architecture[i]);
            for (const json::value& weight :
                    arrayField(neurons[j], "weights")) {
                weights.push_back(toNumber(weight));
            }
            network.setNeuron(i, j, weights,
                              toNumber(field(neurons[j], "bias")));
        }
    }
    return network;
}
}  // namespace

void modelfile::save(const std::string& aFileName,
                     const Perceptron& aNetwork) {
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

Perceptron modelfile::load(const std::string& aFileName) {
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
