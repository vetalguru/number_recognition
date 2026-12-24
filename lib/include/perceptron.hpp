// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_PERCEPTRON_HPP_
#define LIB_INCLUDE_PERCEPTRON_HPP_

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "include/neuron.hpp"

class ThreadPool;

// Samples to train on or to check with. The network reads them one by one, so
// the source may keep them in any compact form.
struct Samples {
    std::size_t count = 0;
    std::size_t inputSize = 0;
    std::size_t targetSize = 0;
    // Writes the input and the expected output of sample aIndex. It is called
    // from one thread.
    std::function<void(std::size_t aIndex, double* aInput,
                       double* aTarget)> read;
};

struct EpochReport {
    int epoch = 0;  // Counted from 1
    int epochs = 0;
    double loss = 0.0;  // Average for one sample
};

// The default values were picked on 10,000 images set aside from the MNIST
// training set, for the hidden layers of kDefaultHiddenLayers
struct TrainingOptions {
    int epochs = 15;
    double learningRate = 0.1;
    std::size_t batchSize = 32;
    std::uint32_t seed = 1;  // Order of the samples
    unsigned threads = 0;    // 0 is one for each CPU
    // Is called after each epoch, may be empty
    std::function<void(const EpochReport&)> onEpoch;
    // Is polled after each batch. The training stops when it returns true.
    std::function<bool()> isCancelled;
};

constexpr std::array<std::size_t, 2> kDefaultHiddenLayers{256, 128};

enum class TrainingResult {
    COMPLETED,
    CANCELLED,
    DIVERGED  // The weights overflowed: the learning rate is too high
};

struct Evaluation {
    std::size_t correct = 0;
    std::size_t count = 0;

    double accuracy() const noexcept {
        return count == 0 ? 0.0 : static_cast<double>(correct) /
                                      static_cast<double>(count);
    }
};

// A fully connected feed-forward network, trained by stochastic gradient
// descent on small batches.
class Perceptron {
 public:
    enum class Output {
        // Independent sigmoids, trained on the squared error
        SIGMOID,
        // Probabilities that add up to 1, trained on the cross-entropy
        SOFTMAX
    };

    // aLayers holds the layer sizes, the input one included. The first weights
    // depend only on aSeed. Throws std::invalid_argument on wrong sizes.
    explicit Perceptron(const std::vector<std::size_t>& aLayers,
        Neuron::ActivationFunction aHidden = Neuron::ActivationFunction::RELU,
        Output aOutput = Output::SOFTMAX,
        std::uint32_t aSeed = 1);

    // Returns the values of the output layer.
    // Throws std::invalid_argument if the input has a wrong size.
    std::vector<double> predict(const std::vector<double>& aInput) const;

    // The result depends on the samples, the options and the first weights,
    // and does not depend on the number of threads.
    // Throws std::invalid_argument on wrong options or sizes of the samples.
    TrainingResult train(const Samples& aSamples,
                         const TrainingOptions& aOptions);

    // Counts the samples where the largest output is the expected one
    Evaluation evaluate(const Samples& aSamples, unsigned aThreads = 0) const;

    std::vector<std::size_t> architecture() const;
    const std::vector<std::vector<Neuron>>& layers() const noexcept;
    Neuron::ActivationFunction hiddenFunction() const noexcept;
    Output output() const noexcept;

    // Throws std::out_of_range if there is no such neuron and
    // std::invalid_argument if the number of weights is wrong
    void setNeuron(std::size_t aLayer, std::size_t aNeuron,
                   const std::vector<double>& aWeights, double aBias);

 private:
    // Values of one batch: a row for each sample
    struct Batch;

    std::size_t inputSize() const noexcept;
    std::size_t outputSize() const noexcept;
    void checkSamples(const Samples& aSamples) const;
    // NOLINTNEXTLINE(build/include_what_you_use)
    void forward(Batch* aBatch, ThreadPool* aPool) const;
    double computeOutputDeltas(Batch* aBatch) const;
    void propagateDeltas(Batch* aBatch, ThreadPool* aPool) const;
    void updateWeights(const Batch& aBatch, double aLearningRate,
                       ThreadPool* aPool);

    std::vector<std::vector<Neuron>> m_layers;
    Neuron::ActivationFunction m_hidden;
    Output m_output;
};

// Index of the largest value, 0 for an empty vector
std::size_t indexOfMax(const std::vector<double>& aValues) noexcept;

#endif  // LIB_INCLUDE_PERCEPTRON_HPP_
