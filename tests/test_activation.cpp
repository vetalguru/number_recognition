// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "include/activation.hpp"
#include "include/reference.hpp"

class ActivationTest : public ::testing::TestWithParam<std::string> {
 protected:
    const Activation& m_activation = findActivation(GetParam());
    // No points where the functions have a corner
    const std::vector<float> m_points{-50.0F, -4.0F, -1.3F, -0.2F, 0.1F,
                                      0.9F, 2.5F, 6.0F, 50.0F};
};

TEST_P(ActivationTest, HasItsName) {
    EXPECT_EQ(m_activation.name(), GetParam());
}

TEST_P(ActivationTest, MatchesFormula) {
    auto values = m_points;

    m_activation.apply(values.data(), values.size());

    for (std::size_t i = 0; i < values.size(); ++i) {
        EXPECT_NEAR(values[i], reference::activate(GetParam(), m_points[i]),
                    1e-6) << "at " << m_points[i];
    }
}

TEST_P(ActivationTest, DerivativeMatchesNumericOne) {
    constexpr double step = 1e-5;
    auto outputs = m_points;
    m_activation.apply(outputs.data(), outputs.size());
    std::vector<float> deltas(m_points.size(), -2.0F);

    m_activation.multiplyByDerivative(outputs.data(), deltas.data(),
                                      deltas.size());

    for (std::size_t i = 0; i < deltas.size(); ++i) {
        const double x = m_points[i];
        const double derivative = (reference::activate(GetParam(), x + step) -
            reference::activate(GetParam(), x - step)) / (2 * step);
        EXPECT_NEAR(deltas[i], -2 * derivative, 1e-6) << "at " << x;
    }
}

TEST_P(ActivationTest, SuggestsUsefulNumbers) {
    EXPECT_GT(m_activation.learningRate(), 0.0);
    EXPECT_GT(m_activation.weightLimit(784, 128), 0.0F);
    EXPECT_LT(m_activation.weightLimit(784, 128), 0.1F);
}

// The names come from the program, so new functions get here by themselves.
// Their formulas must be added to reference.hpp.
INSTANTIATE_TEST_SUITE_P(All, ActivationTest,
    ::testing::ValuesIn(activationNames()));

TEST(ActivationNamesTest, SigmoidIsLogistic) {
    EXPECT_EQ(&findActivation("sigmoid"), &findActivation("logistic"));
}

TEST(ActivationNamesTest, UnknownName) {
    EXPECT_THROW(findActivation("step"), std::invalid_argument);
    EXPECT_THROW(findActivation(""), std::invalid_argument);
}
