// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_KERNELS_HPP_
#define LIB_INCLUDE_KERNELS_HPP_

#include <array>
#include <cstddef>

// The inner loops of the network. Nearly all the training time is spent here,
// so they take raw pointers and work on four vectors at a time. On x86-64 each
// one is also compiled for AVX2, and the CPU picks the version at start.
namespace kernels {

using Quad = std::array<double, 4>;
using QuadPtr = std::array<const double*, 4>;

// Returns sum(aX[i] * aY[i])
double dot(const double* aX, const double* aY, std::size_t aSize) noexcept;

// Returns the dot products of aX with each of the four vectors
Quad dot4(const double* aX, const QuadPtr& aY, std::size_t aSize) noexcept;

// aY[i] += aFactor * aX[i]
void add(double* aY, double aFactor, const double* aX,
         std::size_t aSize) noexcept;

// aY[i] += aFactors[0] * aX[0][i] + ... + aFactors[3] * aX[3][i]
void add4(double* aY, const Quad& aFactors, const QuadPtr& aX,
          std::size_t aSize) noexcept;

}  // namespace kernels

#endif  // LIB_INCLUDE_KERNELS_HPP_
