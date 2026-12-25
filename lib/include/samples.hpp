// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_SAMPLES_HPP_
#define LIB_INCLUDE_SAMPLES_HPP_

#include <cstddef>
#include <functional>

// Samples to train on or to check with. The network reads them one by one, so
// the source may keep them in any compact form.
struct Samples {
    std::size_t count = 0;
    std::size_t inputSize = 0;
    std::size_t targetSize = 0;
    // Writes the input and the expected answer of sample aIndex. It is called
    // from one thread.
    std::function<void(std::size_t aIndex, float* aInput,
                       float* aTarget)> read;
};

#endif  // LIB_INCLUDE_SAMPLES_HPP_
