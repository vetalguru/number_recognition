// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_KERNELS_HPP_
#define LIB_INCLUDE_KERNELS_HPP_

#include <array>
#include <cstddef>

// The inner loops of the network. Nearly all the training time is spent here,
// so they take raw pointers and work on four vectors at a time. On x86-64 each
// one is also compiled for AVX2, and the CPU picks the version at start.
namespace kernels {

using Quad = std::array<float, 4>;
using QuadPtr = std::array<const float*, 4>;

// Returns sum(aX[i] * aY[i])
float dot(const float* aX, const float* aY, std::size_t aSize) noexcept;

// Returns the dot products of aX with each of the four vectors
Quad dot4(const float* aX, const QuadPtr& aY, std::size_t aSize) noexcept;

// aY[i] += aFactor * aX[i]
void add(float* aY, float aFactor, const float* aX,
         std::size_t aSize) noexcept;

// aY[i] += aFactors[0] * aX[0][i] + ... + aFactors[3] * aX[3][i]
void add4(float* aY, const Quad& aFactors, const QuadPtr& aX,
          std::size_t aSize) noexcept;

}  // namespace kernels

#endif  // LIB_INCLUDE_KERNELS_HPP_
