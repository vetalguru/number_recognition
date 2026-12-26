// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

#include "include/augmentation.hpp"

namespace {
constexpr std::size_t kSide = 28;
constexpr double kMiddle = 14.0;  // Between the pixels 13 and 14

// One image with a filled rectangle
Samples rectangle(std::size_t aLeft, std::size_t aTop, std::size_t aWidth,
                  std::size_t aHeight) {
    Samples result;
    result.count = 1;
    result.inputSize = kSide * kSide;
    result.targetSize = 2;
    result.read = [=](std::size_t /*aIndex*/, float* aInput, float* aTarget) {
        std::fill(aInput, aInput + kSide * kSide, 0.0F);
        for (std::size_t y = aTop; y < aTop + aHeight; ++y) {
            for (std::size_t x = aLeft; x < aLeft + aWidth; ++x) {
                aInput[y * kSide + x] = 1.0F;
            }
        }
        aTarget[0] = 0.0F;
        aTarget[1] = 1.0F;
    };
    return result;
}

std::vector<float> read(const Samples& aSamples) {
    std::vector<float> image(aSamples.inputSize, -1.0F);
    std::vector<float> target(aSamples.targetSize, -1.0F);
    aSamples.read(0, image.data(), target.data());
    EXPECT_EQ(target, (std::vector<float>{0.0F, 1.0F}));
    return image;
}

struct Shape {
    double mass = 0.0;
    double x = 0.0;  // Center of mass
    double y = 0.0;
    double width = 0.0;  // Standard deviations
    double height = 0.0;
    double angle = 0.0;  // Degrees from the vertical, clockwise
};

Shape measure(const std::vector<float>& aImage) {
    Shape result;
    const auto average = [&](const auto& aValue) {
        double sum = 0.0;
        for (std::size_t i = 0; i < aImage.size(); ++i) {
            const std::size_t row = i / kSide;
            const std::size_t column = i % kSide;
            sum += static_cast<double>(aImage[i]) *
                   aValue(static_cast<double>(column) + 0.5,
                          static_cast<double>(row) + 0.5);
        }
        return result.mass > 0.0 ? sum / result.mass : sum;
    };
    result.mass = average([](double, double) { return 1.0; });
    result.x = average([](double x, double) { return x; });
    result.y = average([](double, double y) { return y; });
    const auto dx = [&](double x) { return x - result.x; };
    const auto dy = [&](double y) { return y - result.y; };
    const double xx =
        average([&](double x, double) { return dx(x) * dx(x); });
    const double yy =
        average([&](double, double y) { return dy(y) * dy(y); });
    const double xy =
        average([&](double x, double y) { return dx(x) * dy(y); });
    result.width = std::sqrt(xx);
    result.height = std::sqrt(yy);
    result.angle = 0.5 * std::atan2(-2.0 * xy, yy - xx) * 180.0 / 3.14159265;
    return result;
}

// Calls aCheck for many random versions of the image
template <typename Check>
void forVersions(const Samples& aSamples, const AugmentationConfig& aConfig,
                 const Check& aCheck) {
    const Samples samples = augment(aSamples, aConfig, 1);
    for (int i = 0; i < 200; ++i) {
        aCheck(measure(read(samples)));
    }
}
}  // namespace

TEST(AugmentationTest, DoesNothingIfDisabled) {
    const Samples samples = rectangle(5, 6, 7, 8);

    EXPECT_EQ(read(augment(samples, AugmentationConfig::none(), 1)),
              read(samples));
}

TEST(AugmentationTest, SmallChangesKeepTheImage) {
    const Samples samples = rectangle(5, 6, 7, 8);
    const auto expected = read(samples);

    const auto actual = read(augment(samples, {1e-6, 1e-6, 1e-6}, 1));

    for (std::size_t i = 0; i < expected.size(); ++i) {
        ASSERT_NEAR(actual[i], expected[i], 1e-4);
    }
}

TEST(AugmentationTest, Shifts) {
    double left = 0.0;
    double right = 0.0;
    double top = 0.0;
    double bottom = 0.0;
    forVersions(rectangle(11, 9, 6, 10), {0.0, 3.0, 0.0},
        [&](const Shape& aShape) {
            EXPECT_NEAR(aShape.mass, 60.0, 0.01);
            left = std::min(left, aShape.x - kMiddle);
            right = std::max(right, aShape.x - kMiddle);
            top = std::min(top, aShape.y - kMiddle);
            bottom = std::max(bottom, aShape.y - kMiddle);
        });

    EXPECT_NEAR(left, -3.0, 0.2);
    EXPECT_NEAR(right, 3.0, 0.2);
    EXPECT_NEAR(top, -3.0, 0.2);
    EXPECT_NEAR(bottom, 3.0, 0.2);
}

TEST(AugmentationTest, Rotates) {
    double smallest = 0.0;
    double largest = 0.0;
    forVersions(rectangle(12, 4, 4, 20), {20.0, 0.0, 0.0},
        [&](const Shape& aShape) {
            EXPECT_NEAR(aShape.x, kMiddle, 0.05);
            EXPECT_NEAR(aShape.y, kMiddle, 0.05);
            EXPECT_NEAR(aShape.mass, 80.0, 1.0);
            smallest = std::min(smallest, aShape.angle);
            largest = std::max(largest, aShape.angle);
        });

    EXPECT_NEAR(smallest, -20.0, 1.0);
    EXPECT_NEAR(largest, 20.0, 1.0);
}

TEST(AugmentationTest, Scales) {
    const Samples samples = rectangle(9, 9, 10, 10);
    const double before = measure(read(samples)).width;
    double smallest = 10.0;
    double largest = 0.0;
    bool isStretched = false;
    forVersions(samples, {0.0, 0.0, 0.3}, [&](const Shape& aShape) {
        smallest = std::min(smallest, aShape.width / before);
        largest = std::max(largest, aShape.width / before);
        isStretched = isStretched || aShape.width > aShape.height * 1.2;
    });

    EXPECT_NEAR(smallest, 0.7, 0.04);
    EXPECT_NEAR(largest, 1.3, 0.04);
    EXPECT_TRUE(isStretched);
}

// Parts that leave the image must not come back or break anything
TEST(AugmentationTest, SurvivesLargeChanges) {
    forVersions(rectangle(0, 0, kSide, kSide), {180.0, 100.0, 0.9},
        [](const Shape& aShape) {
            EXPECT_GE(aShape.mass, 0.0);
            EXPECT_LE(aShape.mass, static_cast<double>(kSide * kSide) + 0.01);
        });
}

TEST(AugmentationTest, DependsOnSeedAndOrder) {
    const Samples samples = rectangle(11, 9, 6, 10);
    const Samples first = augment(samples, AugmentationConfig(), 1);
    const auto image = read(first);

    EXPECT_NE(read(first), image);
    EXPECT_EQ(read(augment(samples, AugmentationConfig(), 1)), image);
    EXPECT_NE(read(augment(samples, AugmentationConfig(), 2)), image);
}

TEST(AugmentationTest, RejectsWrongValues) {
    Samples samples = rectangle(5, 6, 7, 8);
    EXPECT_THROW(augment(samples, {-1.0, 0.0, 0.0}, 1), std::invalid_argument);
    samples.inputSize = 783;
    EXPECT_THROW(augment(samples, AugmentationConfig(), 1),
                 std::invalid_argument);
}
