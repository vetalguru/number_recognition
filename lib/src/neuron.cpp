// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#include "include/neuron.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

#include "include/kernels.hpp"

Neuron::Neuron(std::size_t aNumInputs, ActivationFunction aFunction)
    : m_weights(aNumInputs, 0.0)
    , m_function(aFunction) {
}

double Neuron::bias() const noexcept {
    return m_bias;
}

void Neuron::setBias(double aBias) noexcept {
    m_bias = aBias;
}

double Neuron::weight(std::size_t aIndex) const noexcept {
    return aIndex < m_weights.size() ? m_weights[aIndex] : 0.0;
}

void Neuron::setWeight(std::size_t aIndex, double aValue) noexcept {
    if (aIndex < m_weights.size()) {
        m_weights[aIndex] = aValue;
    }
}

std::vector<double>& Neuron::weights() noexcept {
    return m_weights;
}

const std::vector<double>& Neuron::cweights() const noexcept {
    return m_weights;
}

Neuron::ActivationFunction Neuron::function() const noexcept {
    return m_function;
}

double Neuron::output(const std::vector<double>& aInput) const {
    if (aInput.size() != m_weights.size()) {
        throw std::invalid_argument("Neuron: wrong number of inputs");
    }

    return activate(m_bias +
        kernels::dot(m_weights.data(), aInput.data(), aInput.size()));
}

double Neuron::activate(double aValue) const noexcept {
    switch (m_function) {
        case ActivationFunction::SIGMOID:
            return 1.0 / (1.0 + std::exp(-aValue));
        case ActivationFunction::RELU:
            return std::max(0.0, aValue);
        case ActivationFunction::LINEAR:
            break;
    }
    return aValue;
}

double Neuron::derivativeFromOutput(double aOutput) const noexcept {
    switch (m_function) {
        case ActivationFunction::SIGMOID:
            return aOutput * (1.0 - aOutput);
        case ActivationFunction::RELU:
            return aOutput > 0.0 ? 1.0 : 0.0;
        case ActivationFunction::LINEAR:
            break;
    }
    return 1.0;
}
