// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include "include/augmentation.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <random>
#include <stdexcept>
#include <vector>

#include "include/randomnumbers.hpp"

namespace {
std::ptrdiff_t sideOf(const Samples& aSamples) {
    const auto side = static_cast<std::size_t>(
        std::lround(std::sqrt(static_cast<double>(aSamples.inputSize))));
    if (side * side != aSamples.inputSize) {
        throw std::invalid_argument("Only square images can be changed");
    }
    return static_cast<std::ptrdiff_t>(side);
}

class Augmenter {
 public:
    Augmenter(const Samples& aSamples, const AugmentationConfig& aConfig,
              std::uint32_t aSeed)
        : m_samples(aSamples)
        , m_config(aConfig)
        , m_generator(aSeed)
        , m_side(sideOf(aSamples))
        , m_frameSide(m_side + 2 * kFrame)
        , m_image(aSamples.inputSize)
        , m_framed(static_cast<std::size_t>(m_frameSide * m_frameSide), 0.0F) {
    }

    void read(std::size_t aIndex, float* aInput, float* aTarget) {
        m_samples.read(aIndex, m_image.data(), aTarget);
        for (std::ptrdiff_t y = 0; y < m_side; ++y) {
            std::copy_n(m_image.data() + y * m_side, m_side,
                        m_framed.data() + (y + kFrame) * m_frameSide + kFrame);
        }

        constexpr double kRadiansInDegree = 3.14159265358979323846 / 180.0;
        const double angle = random(m_config.rotation) * kRadiansInDegree;
        const double scaleX = 1.0 + random(m_config.scale);
        const double scaleY = 1.0 + random(m_config.scale);
        const double shiftX = random(m_config.shift);
        const double shiftY = random(m_config.shift);

        // Goes over the pixels of the result and finds where each one was
        const double middle = static_cast<double>(m_side - 1) / 2.0;
        const auto center = static_cast<float>(middle) +
                            static_cast<float>(kFrame);
        const auto cosX = static_cast<float>(std::cos(angle) / scaleX);
        const auto sinX = static_cast<float>(std::sin(angle) / scaleX);
        const auto cosY = static_cast<float>(std::cos(angle) / scaleY);
        const auto sinY = static_cast<float>(std::sin(angle) / scaleY);
        for (std::ptrdiff_t y = 0; y < m_side; ++y) {
            const auto fromY = static_cast<float>(
                static_cast<double>(y) - middle - shiftY);
            for (std::ptrdiff_t x = 0; x < m_side; ++x) {
                const auto fromX = static_cast<float>(
                    static_cast<double>(x) - middle - shiftX);
                aInput[y * m_side + x] =
                    pixelAt(center + fromX * cosX + fromY * sinX,
                            center + fromY * cosY - fromX * sinY);
            }
        }
    }

 private:
    // Empty pixels around the image. Points far outside move to them.
    static constexpr std::ptrdiff_t kFrame = 2;

    double random(double aLimit) {
        return aLimit * randomFromMinusOneToOne(&m_generator);
    }

    // The value between the four pixels around the point of the framed image
    float pixelAt(float aX, float aY) const {
        const auto last = static_cast<float>(m_frameSide - kFrame);
        const float x = std::min(std::max(aX, 0.0F), last);
        const float y = std::min(std::max(aY, 0.0F), last);
        const auto left = static_cast<std::ptrdiff_t>(x);
        const auto top = static_cast<std::ptrdiff_t>(y);
        const float partX = x - static_cast<float>(left);
        const float partY = y - static_cast<float>(top);
        const float* upper = m_framed.data() + top * m_frameSide + left;
        const float* lower = upper + m_frameSide;
        return (upper[0] * (1.0F - partX) + upper[1] * partX) *
                   (1.0F - partY) +
               (lower[0] * (1.0F - partX) + lower[1] * partX) * partY;
    }

    Samples m_samples;
    AugmentationConfig m_config;
    std::mt19937 m_generator;
    std::ptrdiff_t m_side;
    std::ptrdiff_t m_frameSide;
    std::vector<float> m_image;
    std::vector<float> m_framed;
};
}  // namespace

Samples augment(const Samples& aSamples, const AugmentationConfig& aConfig,
                std::uint32_t aSeed) {
    check(aConfig);
    if (!aConfig.isEnabled()) {
        return aSamples;
    }

    // Copies of the result share the random numbers
    const auto augmenter =
        std::make_shared<Augmenter>(aSamples, aConfig, aSeed);
    Samples result = aSamples;
    result.read = [augmenter](std::size_t aIndex, float* aInput,
                              float* aTarget) {
        augmenter->read(aIndex, aInput, aTarget);
    };
    return result;
}
