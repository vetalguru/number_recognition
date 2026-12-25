// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_ACTIVATION_HPP_
#define LIB_INCLUDE_ACTIVATION_HPP_

#include <cstddef>
#include <string>
#include <vector>

// The activation function of a hidden layer. Objects have no state, there is
// one for each function.
//
// To add a function, write a class in activation.cpp and add it to the list
// there. The network, the files and both programs find it by its name.
class Activation {
 public:
    Activation() = default;
    virtual ~Activation() = default;

    Activation(const Activation&) = delete;
    Activation& operator=(const Activation&) = delete;
    Activation(Activation&&) = delete;
    Activation& operator=(Activation&&) = delete;

    // The name in files and on the command line
    virtual const char* name() const noexcept = 0;

    // Replaces each value x with f(x)
    virtual void apply(float* aValues, std::size_t aSize) const noexcept = 0;

    // Multiplies each delta by the derivative of the function at the point
    // where it returned aOutputs[i]. It takes the results of apply(), not its
    // arguments: they are the only values the training keeps.
    virtual void multiplyByDerivative(const float* aOutputs, float* aDeltas,
                                      std::size_t aSize) const noexcept = 0;

    // The first weights are random numbers from -limit to limit. The right
    // limit keeps the spread of the values about the same in all layers.
    virtual float weightLimit(std::size_t aInputs,
                              std::size_t aOutputs) const noexcept;

    // The learning rate to start with: functions with small derivatives need
    // larger steps. The values were picked on 10,000 images set aside from
    // the MNIST training set.
    virtual double learningRate() const noexcept = 0;
};

// Throws std::invalid_argument if there is no function with this name.
// "sigmoid" is the same as "logistic".
const Activation& findActivation(const std::string& aName);

std::vector<std::string> activationNames();

#endif  // LIB_INCLUDE_ACTIVATION_HPP_
