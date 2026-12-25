// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_DENSELAYER_HPP_
#define LIB_INCLUDE_DENSELAYER_HPP_

#include <cstddef>
#include <random>
#include <vector>

class ThreadPool;

// The neurons of one layer: each is connected to all the inputs. The layer
// only computes weighted sums, the activation function is applied to them
// outside.
//
// All methods for batches take matrices with a row for each sample.
class DenseLayer {
 public:
    // All weights are 0
    DenseLayer(std::size_t aInputs, std::size_t aOutputs);

    std::size_t inputs() const noexcept;
    std::size_t outputs() const noexcept;

    // Row N holds the weights of neuron N
    const std::vector<float>& weights() const noexcept;
    const std::vector<float>& biases() const noexcept;

    // Throws std::invalid_argument if the sizes are wrong
    void setWeights(std::vector<float> aWeights, std::vector<float> aBiases);

    // Sets random weights from -aLimit to aLimit
    void randomize(float aLimit, std::mt19937* aGenerator);

    void computeSums(const float* aInputs, std::size_t aCount, float* aSums,
                     ThreadPool* aPool) const;

    // Passes the deltas of the sums back to the inputs
    void computeInputDeltas(const float* aSumDeltas, std::size_t aCount,
                            float* aInputDeltas, ThreadPool* aPool) const;

    // Moves the weights along the deltas. The result does not depend on the
    // number of threads: each one owns some neurons.
    void update(const float* aInputs, const float* aSumDeltas,
                std::size_t aCount, float aRate, ThreadPool* aPool);

 private:
    const float* row(std::size_t aNeuron) const noexcept;

    std::size_t m_inputs;
    std::size_t m_outputs;
    std::vector<float> m_weights;
    std::vector<float> m_biases;
};

#endif  // LIB_INCLUDE_DENSELAYER_HPP_
