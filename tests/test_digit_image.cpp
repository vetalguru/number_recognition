// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <numeric>
#include <stdexcept>
#include <vector>

#include "include/digitimage.hpp"

namespace {
constexpr std::size_t kSize = 28;

DigitDrawing emptyDrawing(std::size_t aSize) {
    return {aSize, aSize, std::vector<std::uint8_t>(aSize * aSize, 0)};
}

void fill(DigitDrawing* aDrawing, std::size_t aLeft, std::size_t aTop,
          std::size_t aWidth, std::size_t aHeight) {
    for (std::size_t y = aTop; y < aTop + aHeight; ++y) {
        for (std::size_t x = aLeft; x < aLeft + aWidth; ++x) {
            aDrawing->ink[y * aDrawing->width + x] = 255;
        }
    }
}

// True if exactly the given rectangle is filled
void expectRectangle(const std::vector<double>& aImage, std::size_t aLeft,
                     std::size_t aTop, std::size_t aWidth,
                     std::size_t aHeight) {
    ASSERT_EQ(aImage.size(), kSize * kSize);
    for (std::size_t y = 0; y < kSize; ++y) {
        for (std::size_t x = 0; x < kSize; ++x) {
            const bool isInside = x >= aLeft && x < aLeft + aWidth &&
                                  y >= aTop && y < aTop + aHeight;
            ASSERT_NEAR(aImage[y * kSize + x], isInside ? 1.0 : 0.0, 1e-12)
                << "at " << x << ", " << y;
        }
    }
}
}  // namespace

TEST(DigitImageTest, NothingIsDrawn) {
    EXPECT_TRUE(toMnistInput(emptyDrawing(280)).empty());
    EXPECT_TRUE(toMnistInput({}).empty());
}

TEST(DigitImageTest, WrongSize) {
    EXPECT_THROW(toMnistInput({10, 10, {1, 2, 3}}), std::invalid_argument);
}

TEST(DigitImageTest, ScalesDownAndCenters) {
    auto drawing = emptyDrawing(280);
    fill(&drawing, 5, 70, 100, 200);

    expectRectangle(toMnistInput(drawing), 10, 5, 10, 20);
}

TEST(DigitImageTest, ScalesUp) {
    auto drawing = emptyDrawing(280);
    fill(&drawing, 270, 0, 10, 4);

    expectRectangle(toMnistInput(drawing), 5, 11, 20, 8);
}

TEST(DigitImageTest, DotFillsTheField) {
    auto drawing = emptyDrawing(280);
    fill(&drawing, 100, 100, 1, 1);

    expectRectangle(toMnistInput(drawing), 5, 5, 20, 20);
}

TEST(DigitImageTest, ThinLineDoesNotDisappear) {
    auto drawing = emptyDrawing(280);
    fill(&drawing, 40, 10, 1, 250);

    const auto image = toMnistInput(drawing);

    EXPECT_NEAR(std::accumulate(image.begin(), image.end(), 0.0), 20.0, 1e-9);
}

TEST(DigitImageTest, PlaceDoesNotMatter) {
    auto first = emptyDrawing(280);
    fill(&first, 0, 0, 57, 133);
    fill(&first, 57, 100, 40, 33);
    auto second = emptyDrawing(280);
    fill(&second, 101, 93, 57, 133);
    fill(&second, 158, 193, 40, 33);

    const auto expected = toMnistInput(first);
    const auto actual = toMnistInput(second);

    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        ASSERT_NEAR(actual[i], expected[i], 1e-9);
    }
}

// MNIST puts the center of mass, not of the frame, in the middle
TEST(DigitImageTest, CentersByMass) {
    auto drawing = emptyDrawing(200);
    fill(&drawing, 0, 0, 200, 60);
    fill(&drawing, 0, 60, 60, 140);

    const auto image = toMnistInput(drawing);

    double sum = 0.0;
    double sumX = 0.0;
    double sumY = 0.0;
    for (std::size_t y = 0; y < kSize; ++y) {
        for (std::size_t x = 0; x < kSize; ++x) {
            const double ink = image[y * kSize + x];
            sum += ink;
            sumX += ink * (static_cast<double>(x) + 0.5);
            sumY += ink * (static_cast<double>(y) + 0.5);
        }
    }
    EXPECT_NEAR(sumX / sum, 14.5, 0.5);
    EXPECT_NEAR(sumY / sum, 14.5, 0.5);
}
