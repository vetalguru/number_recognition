// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include "include/digitimage.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

#include "include/mnistcsvdataset.hpp"

namespace {
constexpr std::size_t kFieldSize = MnistCsvDataSet::kMnistImageWidth;
constexpr std::size_t kDigitSize = 20;
constexpr double kMiddle = 14.5;
constexpr double kMaxInk = 255.0;

struct Box {
    std::size_t left = 0;
    std::size_t top = 0;
    std::size_t width = 0;
    std::size_t height = 0;
};

Box findDigit(const DigitDrawing& aDrawing) {
    std::size_t left = aDrawing.width;
    std::size_t top = aDrawing.height;
    std::size_t right = 0;
    std::size_t bottom = 0;
    for (std::size_t y = 0; y < aDrawing.height; ++y) {
        for (std::size_t x = 0; x < aDrawing.width; ++x) {
            if (aDrawing.ink[y * aDrawing.width + x] != 0) {
                left = std::min(left, x);
                top = std::min(top, y);
                right = std::max(right, x + 1);
                bottom = std::max(bottom, y + 1);
            }
        }
    }
    if (right == 0) {
        return {};
    }
    return {left, top, right - left, bottom - top};
}

// The average ink of the part of the drawing under one pixel of the result
double averageInk(const DigitDrawing& aDrawing, double aLeft, double aTop,
                  double aWidth, double aHeight) {
    const double right = aLeft + aWidth;
    const double bottom = aTop + aHeight;
    double sum = 0.0;
    for (auto y = static_cast<std::size_t>(aTop);
            y < aDrawing.height && static_cast<double>(y) < bottom; ++y) {
        const auto row = static_cast<double>(y);
        const double rowPart =
            std::min(row + 1.0, bottom) - std::max(row, aTop);
        for (auto x = static_cast<std::size_t>(aLeft);
                x < aDrawing.width && static_cast<double>(x) < right; ++x) {
            const auto column = static_cast<double>(x);
            const double columnPart =
                std::min(column + 1.0, right) - std::max(column, aLeft);
            sum += rowPart * columnPart *
                   aDrawing.ink[y * aDrawing.width + x];
        }
    }
    return sum / (aWidth * aHeight);
}

std::size_t scaled(std::size_t aSize, double aScale) {
    const double size = std::round(static_cast<double>(aSize) / aScale);
    return std::max<std::size_t>(1, static_cast<std::size_t>(size));
}

// Where to put the digit so that its center of mass gets to the middle. In
// MNIST it is the center of the pixel number 14, counted from 0.
std::size_t offset(double aCenter, std::size_t aSize) {
    // Symmetric digits are often exactly half a pixel off. The small number
    // keeps rounding errors from moving them now left, now right.
    constexpr double kRoundingError = 1e-6;
    const double result = std::floor(kMiddle - aCenter + 0.5 + kRoundingError);
    return static_cast<std::size_t>(std::clamp(result, 0.0,
        static_cast<double>(kFieldSize - aSize)));
}
}  // namespace

std::vector<float> toMnistInput(const DigitDrawing& aDrawing) {
    if (aDrawing.ink.size() != aDrawing.width * aDrawing.height) {
        throw std::invalid_argument("Wrong size of the drawing");
    }

    const Box box = findDigit(aDrawing);
    if (box.width == 0) {
        return {};
    }

    const double scale = static_cast<double>(std::max(box.width, box.height)) /
                         static_cast<double>(kDigitSize);
    const std::size_t width = scaled(box.width, scale);
    const std::size_t height = scaled(box.height, scale);
    const double cellWidth =
        static_cast<double>(box.width) / static_cast<double>(width);
    const double cellHeight =
        static_cast<double>(box.height) / static_cast<double>(height);

    std::vector<float> digit(width * height);
    double sum = 0.0;
    double sumX = 0.0;
    double sumY = 0.0;
    for (std::size_t y = 0; y < height; ++y) {
        for (std::size_t x = 0; x < width; ++x) {
            const auto column = static_cast<double>(x);
            const auto row = static_cast<double>(y);
            const double ink = averageInk(aDrawing,
                static_cast<double>(box.left) + column * cellWidth,
                static_cast<double>(box.top) + row * cellHeight,
                cellWidth, cellHeight);
            digit[y * width + x] = static_cast<float>(ink / kMaxInk);
            sum += ink;
            sumX += ink * (column + 0.5);
            sumY += ink * (row + 0.5);
        }
    }

    const std::size_t left = offset(sumX / sum, width);
    const std::size_t top = offset(sumY / sum, height);
    std::vector<float> result(kFieldSize * kFieldSize, 0.0F);
    for (std::size_t y = 0; y < height; ++y) {
        std::copy_n(digit.begin() + static_cast<std::ptrdiff_t>(y * width),
                    width,
                    result.begin() + static_cast<std::ptrdiff_t>(
                        (top + y) * kFieldSize + left));
    }
    return result;
}
