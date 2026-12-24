// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_DIGITIMAGE_HPP_
#define LIB_INCLUDE_DIGITIMAGE_HPP_

#include <cstddef>
#include <cstdint>
#include <vector>

// A drawing: 0 is empty paper, 255 is full ink, row by row
struct DigitDrawing {
    std::size_t width = 0;
    std::size_t height = 0;
    std::vector<std::uint8_t> ink;
};

// Turns a drawing into the input of the network the way MNIST was made: the
// digit is cut out, scaled to fit 20x20 pixels and put on a 28x28 field with
// its center of mass in the middle. Without it the network sees digits of
// unfamiliar size in unfamiliar places. Returns an empty vector if nothing is
// drawn. Throws std::invalid_argument if the sizes don't match.
std::vector<double> toMnistInput(const DigitDrawing& aDrawing);

#endif  // LIB_INCLUDE_DIGITIMAGE_HPP_
