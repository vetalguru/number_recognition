// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include "include/kernels.hpp"

// Each loop is written once as an inline function and compiled twice: for any
// CPU and for one with AVX2. This works in every system, while "target_clones"
// of the compilers needs Linux.
#define KERNEL_INLINE inline __attribute__((always_inline))
#define KERNEL_AVX2 __attribute__((target("avx2,fma")))

namespace kernels {

namespace {

KERNEL_INLINE float dotLoop(const float* aX, const float* aY,
                            std::size_t aSize) noexcept {
    float sum = 0.0F;
#pragma omp simd reduction(+:sum)
    for (std::size_t i = 0; i < aSize; ++i) {
        sum += aX[i] * aY[i];
    }
    return sum;
}

KERNEL_INLINE Quad dot4Loop(const float* aX, const QuadPtr& aY,
                            std::size_t aSize) noexcept {
    const float* y0 = aY[0];
    const float* y1 = aY[1];
    const float* y2 = aY[2];
    const float* y3 = aY[3];
    float s0 = 0.0F;
    float s1 = 0.0F;
    float s2 = 0.0F;
    float s3 = 0.0F;
#pragma omp simd reduction(+:s0, s1, s2, s3)
    for (std::size_t i = 0; i < aSize; ++i) {
        s0 += aX[i] * y0[i];
        s1 += aX[i] * y1[i];
        s2 += aX[i] * y2[i];
        s3 += aX[i] * y3[i];
    }
    return {s0, s1, s2, s3};
}

KERNEL_INLINE void addLoop(float* aY, float aFactor, const float* aX,
                           std::size_t aSize) noexcept {
#pragma omp simd
    for (std::size_t i = 0; i < aSize; ++i) {
        aY[i] += aFactor * aX[i];
    }
}

KERNEL_INLINE void add4Loop(float* aY, const Quad& aFactors, const QuadPtr& aX,
                            std::size_t aSize) noexcept {
    const float* x0 = aX[0];
    const float* x1 = aX[1];
    const float* x2 = aX[2];
    const float* x3 = aX[3];
    const float f0 = aFactors[0];
    const float f1 = aFactors[1];
    const float f2 = aFactors[2];
    const float f3 = aFactors[3];
#pragma omp simd
    for (std::size_t i = 0; i < aSize; ++i) {
        aY[i] += f0 * x0[i] + f1 * x1[i] + f2 * x2[i] + f3 * x3[i];
    }
}

#if defined(NUMREC_CPU_DISPATCH) && defined(__x86_64__)
#define NUMREC_HAS_AVX2_VERSIONS

KERNEL_AVX2 float dotAvx2(const float* aX, const float* aY,
                          std::size_t aSize) noexcept {
    return dotLoop(aX, aY, aSize);
}

KERNEL_AVX2 Quad dot4Avx2(const float* aX, const QuadPtr& aY,
                          std::size_t aSize) noexcept {
    return dot4Loop(aX, aY, aSize);
}

KERNEL_AVX2 void addAvx2(float* aY, float aFactor, const float* aX,
                         std::size_t aSize) noexcept {
    addLoop(aY, aFactor, aX, aSize);
}

KERNEL_AVX2 void add4Avx2(float* aY, const Quad& aFactors, const QuadPtr& aX,
                          std::size_t aSize) noexcept {
    add4Loop(aY, aFactors, aX, aSize);
}

// Asks the CPU once, at start
const bool kHasAvx2 = [] {
    __builtin_cpu_init();
    return __builtin_cpu_supports("avx2") != 0 &&
           __builtin_cpu_supports("fma") != 0;
}();
#endif

}  // namespace

float dot(const float* aX, const float* aY, std::size_t aSize) noexcept {
#if defined(NUMREC_HAS_AVX2_VERSIONS)
    if (kHasAvx2) {
        return dotAvx2(aX, aY, aSize);
    }
#endif
    return dotLoop(aX, aY, aSize);
}

Quad dot4(const float* aX, const QuadPtr& aY, std::size_t aSize) noexcept {
#if defined(NUMREC_HAS_AVX2_VERSIONS)
    if (kHasAvx2) {
        return dot4Avx2(aX, aY, aSize);
    }
#endif
    return dot4Loop(aX, aY, aSize);
}

void add(float* aY, float aFactor, const float* aX,
         std::size_t aSize) noexcept {
#if defined(NUMREC_HAS_AVX2_VERSIONS)
    if (kHasAvx2) {
        addAvx2(aY, aFactor, aX, aSize);
        return;
    }
#endif
    addLoop(aY, aFactor, aX, aSize);
}

void add4(float* aY, const Quad& aFactors, const QuadPtr& aX,
          std::size_t aSize) noexcept {
#if defined(NUMREC_HAS_AVX2_VERSIONS)
    if (kHasAvx2) {
        add4Avx2(aY, aFactors, aX, aSize);
        return;
    }
#endif
    add4Loop(aY, aFactors, aX, aSize);
}

}  // namespace kernels
