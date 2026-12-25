// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_NETWORK_HPP_
#define LIB_INCLUDE_NETWORK_HPP_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "include/activation.hpp"
#include "include/config.hpp"
#include "include/denselayer.hpp"
#include "include/loss.hpp"

class ThreadPool;

// A multilayer perceptron: dense layers with activation functions between them
class Network {
 public:
    // The values that go through the network for several samples at once.
    // All matrices have a row for each sample.
    struct Batch {
        std::size_t count = 0;
        // The input, then the outputs of each layer
        std::vector<std::vector<float>> values;
        // Minus the derivatives of the loss by the sums of each layer
        std::vector<std::vector<float>> deltas;
        std::vector<float> targets;
    };

    // The first weights depend only on aSeed. Throws std::invalid_argument if
    // the settings are wrong.
    explicit Network(const NetworkConfig& aConfig, std::uint32_t aSeed = 1);

    // Throws std::invalid_argument if the input has a wrong size
    std::vector<float> predict(const std::vector<float>& aInput) const;

    Batch createBatch(std::size_t aCapacity) const;
    // Fills the outputs of all layers from the input
    // NOLINTNEXTLINE(build/include_what_you_use)
    void forward(Batch* aBatch, ThreadPool* aPool) const;
    // One step of the gradient descent for a batch after forward(). Returns
    // the loss of the batch before the step. Changes nothing if the loss is
    // not a finite number.
    double learn(Batch* aBatch, double aLearningRate, ThreadPool* aPool);

    std::size_t inputs() const noexcept;
    std::size_t outputs() const noexcept;
    // The settings that make a network of the same shape
    NetworkConfig config() const;
    // The one that suits all the activation functions
    double suggestedLearningRate() const noexcept;

    const std::vector<DenseLayer>& layers() const noexcept;
    // Throws std::out_of_range or std::invalid_argument
    void setWeights(std::size_t aLayer, std::vector<float> aWeights,
                    std::vector<float> aBiases);

 private:
    std::vector<DenseLayer> m_layers;
    // For all layers but the last one: it has the loss instead
    std::vector<const Activation*> m_activations;
    const Loss* m_loss;
};

// Index of the largest value, 0 for an empty vector
std::size_t indexOfMax(const std::vector<float>& aValues) noexcept;

#endif  // LIB_INCLUDE_NETWORK_HPP_
