// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include "include/kernels.hpp"

#if defined(NUMREC_CPU_DISPATCH)
#define NUMREC_KERNEL \
    __attribute__((target_clones("arch=x86-64-v3", "default")))
#else
#define NUMREC_KERNEL
#endif

namespace kernels {

NUMREC_KERNEL
double dot(const double* aX, const double* aY, std::size_t aSize) noexcept {
    double sum = 0.0;
#pragma omp simd reduction(+:sum)
    for (std::size_t i = 0; i < aSize; ++i) {
        sum += aX[i] * aY[i];
    }
    return sum;
}

NUMREC_KERNEL
Quad dot4(const double* aX, const QuadPtr& aY, std::size_t aSize) noexcept {
    const double* y0 = aY[0];
    const double* y1 = aY[1];
    const double* y2 = aY[2];
    const double* y3 = aY[3];
    double s0 = 0.0;
    double s1 = 0.0;
    double s2 = 0.0;
    double s3 = 0.0;
#pragma omp simd reduction(+:s0, s1, s2, s3)
    for (std::size_t i = 0; i < aSize; ++i) {
        s0 += aX[i] * y0[i];
        s1 += aX[i] * y1[i];
        s2 += aX[i] * y2[i];
        s3 += aX[i] * y3[i];
    }
    return {s0, s1, s2, s3};
}

NUMREC_KERNEL
void add(double* aY, double aFactor, const double* aX,
         std::size_t aSize) noexcept {
#pragma omp simd
    for (std::size_t i = 0; i < aSize; ++i) {
        aY[i] += aFactor * aX[i];
    }
}

NUMREC_KERNEL
void add4(double* aY, const Quad& aFactors, const QuadPtr& aX,
          std::size_t aSize) noexcept {
    const double* x0 = aX[0];
    const double* x1 = aX[1];
    const double* x2 = aX[2];
    const double* x3 = aX[3];
    const double f0 = aFactors[0];
    const double f1 = aFactors[1];
    const double f2 = aFactors[2];
    const double f3 = aFactors[3];
#pragma omp simd
    for (std::size_t i = 0; i < aSize; ++i) {
        aY[i] += f0 * x0[i] + f1 * x1[i] + f2 * x2[i] + f3 * x3[i];
    }
}

}  // namespace kernels
