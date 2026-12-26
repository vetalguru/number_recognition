// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_AUGMENTATION_HPP_
#define LIB_INCLUDE_AUGMENTATION_HPP_

#include <cstdint>

#include "include/config.hpp"
#include "include/samples.hpp"

// Returns samples that are a little different each time they are read: the
// images are turned, moved and resized at random. The network then learns the
// digits and not the exact pixels.
//
// The changes depend only on the seed and on the order of reading. If they are
// not enabled, the same samples are returned. Throws std::invalid_argument if
// the settings are wrong or the inputs are not square images.
Samples augment(const Samples& aSamples, const AugmentationConfig& aConfig,
                std::uint32_t aSeed);

#endif  // LIB_INCLUDE_AUGMENTATION_HPP_
