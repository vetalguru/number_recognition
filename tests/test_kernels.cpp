// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <vector>

#include "include/kernels.hpp"

namespace {
constexpr float kTolerance = 1e-2F;

// Small numbers without a pattern the vector code could get right by accident
std::vector<float> numbers(std::size_t aSize, int aSeed) {
    std::vector<float> result(aSize);
    for (std::size_t i = 0; i < aSize; ++i) {
        const int value = (static_cast<int>(i) * 37 + aSeed * 101) % 29;
        result[i] = static_cast<float>(value - 14) / 7.0F;
    }
    return result;
}

double simpleDot(const std::vector<float>& aX,
                 const std::vector<float>& aY) {
    double sum = 0.0;
    for (std::size_t i = 0; i < aX.size(); ++i) {
        sum += static_cast<double>(aX[i]) * aY[i];
    }
    return sum;
}
}  // namespace

// Lengths around the vector sizes check the tails of the loops
class KernelsTest : public ::testing::TestWithParam<std::size_t> {};

TEST_P(KernelsTest, Dot) {
    const auto x = numbers(GetParam(), 1);
    const auto y = numbers(GetParam(), 2);

    EXPECT_NEAR(kernels::dot(x.data(), y.data(), x.size()), simpleDot(x, y),
                kTolerance);
}

TEST_P(KernelsTest, Dot4) {
    const auto x = numbers(GetParam(), 1);
    std::vector<std::vector<float>> y;
    y.reserve(4);
    for (int i = 0; i < 4; ++i) {
        y.push_back(numbers(GetParam(), 2 + i));
    }

    const auto result = kernels::dot4(x.data(),
        {y[0].data(), y[1].data(), y[2].data(), y[3].data()}, x.size());

    for (std::size_t i = 0; i < y.size(); ++i) {
        EXPECT_NEAR(result.at(i), simpleDot(x, y[i]), kTolerance);
    }
}

TEST_P(KernelsTest, Add) {
    constexpr float factor = -1.5F;
    const auto x = numbers(GetParam(), 1);
    const auto before = numbers(GetParam(), 2);
    auto y = before;

    kernels::add(y.data(), factor, x.data(), x.size());

    for (std::size_t i = 0; i < y.size(); ++i) {
        EXPECT_NEAR(y[i], before[i] + factor * x[i], kTolerance);
    }
}

TEST_P(KernelsTest, Add4) {
    const kernels::Quad factors{0.5F, -2.0F, 3.0F, 0.25F};
    std::vector<std::vector<float>> x;
    x.reserve(4);
    for (int i = 0; i < 4; ++i) {
        x.push_back(numbers(GetParam(), 1 + i));
    }
    auto expected = numbers(GetParam(), 9);
    auto y = expected;

    kernels::add4(y.data(), factors,
        {x[0].data(), x[1].data(), x[2].data(), x[3].data()}, y.size());

    for (std::size_t i = 0; i < y.size(); ++i) {
        for (std::size_t j = 0; j < x.size(); ++j) {
            expected[i] += factors.at(j) * x[j][i];
        }
        EXPECT_NEAR(y[i], expected[i], kTolerance);
    }
}

INSTANTIATE_TEST_SUITE_P(Sizes, KernelsTest,
    ::testing::Values(0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 33, 784));
