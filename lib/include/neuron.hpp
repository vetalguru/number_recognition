// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_NEURON_HPP_
#define LIB_INCLUDE_NEURON_HPP_

#include <cstddef>
#include <vector>

class Neuron {
 public:
    enum class ActivationFunction {
        SIGMOID,
        RELU,
        LINEAR
    };

    Neuron(std::size_t aNumInputs, ActivationFunction aFunction);

    double bias() const noexcept;
    void setBias(double aBias) noexcept;

    // Reading or writing past the last weight is a no-op that returns 0
    double weight(std::size_t aIndex) const noexcept;
    void setWeight(std::size_t aIndex, double aValue) noexcept;
    std::vector<double>& weights() noexcept;
    const std::vector<double>& cweights() const noexcept;

    ActivationFunction function() const noexcept;

    // Throws std::invalid_argument if the input size is not the weights size
    double output(const std::vector<double>& aInput) const;

    double activate(double aValue) const noexcept;

    // Derivative of the activation function at the point where the function
    // returned aOutput. It takes the result of activate(), not its argument:
    // the training has only the outputs at hand.
    double derivativeFromOutput(double aOutput) const noexcept;

 private:
    std::vector<double> m_weights;
    double m_bias = 0.0;
    ActivationFunction m_function;
};

#endif  // LIB_INCLUDE_NEURON_HPP_
