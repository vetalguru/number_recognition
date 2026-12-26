// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_RANDOMNUMBERS_HPP_
#define LIB_INCLUDE_RANDOMNUMBERS_HPP_

#include <cstdint>
#include <random>

// The standard distributions give different numbers in different standard
// libraries, std::mt19937 itself does not. These functions keep the training
// repeatable everywhere.

inline double randomFromMinusOneToOne(std::mt19937* aGenerator) {
    constexpr double kHalfRange = 2147483648.0;  // 2^31
    return static_cast<double>((*aGenerator)()) / kHalfRange - 1.0;
}

// From 0 to aCount - 1. The count must fit in 32 bits.
inline std::uint64_t randomIndex(std::uint64_t aCount,
                                 std::mt19937* aGenerator) {
    return (static_cast<std::uint64_t>((*aGenerator)()) * aCount) >> 32U;
}

#endif  // LIB_INCLUDE_RANDOMNUMBERS_HPP_
