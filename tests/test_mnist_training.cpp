// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include "include/digitimage.hpp"
#include "include/mnistcsvdataset.hpp"
#include "include/perceptron.hpp"

namespace {
constexpr std::size_t kTrainCount = 10'000;
constexpr std::size_t kTestCount = 2'000;
constexpr std::size_t kFieldSize = 280;

// Draws the digit aScale times larger at the given place of an empty field
DigitDrawing draw(const MnistCsvDataSet::Image_t& aImage, std::size_t aScale,
                  std::size_t aLeft, std::size_t aTop) {
    DigitDrawing result{kFieldSize, kFieldSize,
        std::vector<std::uint8_t>(kFieldSize * kFieldSize, 0)};
    const std::size_t size = MnistCsvDataSet::kMnistImageWidth * aScale;
    for (std::size_t y = 0; y < size; ++y) {
        for (std::size_t x = 0; x < size; ++x) {
            result.ink[(aTop + y) * kFieldSize + aLeft + x] =
                aImage.at(y / aScale * MnistCsvDataSet::kMnistImageWidth +
                          x / aScale);
        }
    }
    return result;
}

// The network that all the tests share
class MnistTrainingTest : public ::testing::Test {
 protected:
    static void SetUpTestSuite() {
        const MnistCsvDataSet trainSet(
            std::string(MNIST_DIR) + "/mnist_train.csv");
        ASSERT_TRUE(trainSet.isLoaded()) << trainSet.error();
        ASSERT_EQ(trainSet.size(), 60'000U);

        TrainingOptions options;
        options.epochs = 3;
        s_network = new Perceptron({MnistCsvDataSet::kMnistImageSize, 64,
                                    MnistCsvDataSet::kMnistNumClasses});
        ASSERT_EQ(s_network->train(trainSet.samples(kTrainCount), options),
                  TrainingResult::COMPLETED);
    }

    static void TearDownTestSuite() {
        delete s_network;
        s_network = nullptr;
    }

    MnistTrainingTest()
        : m_testSet(std::string(MNIST_DIR) + "/mnist_test.csv") {
    }

    double drawingAccuracy(std::size_t aScale, std::size_t aLeft,
                           std::size_t aTop) const {
        Evaluation result;
        result.count = 500;
        for (std::size_t i = 0; i < result.count; ++i) {
            const auto& [label, image] = m_testSet[i];
            const auto input = toMnistInput(draw(image, aScale, aLeft, aTop));
            if (indexOfMax(s_network->predict(input)) == label) {
                ++result.correct;
            }
        }
        return result.accuracy();
    }

    static inline Perceptron* s_network = nullptr;
    MnistCsvDataSet m_testSet;
};
}  // namespace

TEST_F(MnistTrainingTest, RecognizesTestImages) {
    ASSERT_EQ(m_testSet.size(), 10'000U) << m_testSet.error();

    const Evaluation evaluation =
        s_network->evaluate(m_testSet.samples(kTestCount));

    EXPECT_EQ(evaluation.count, kTestCount);
    EXPECT_GT(evaluation.accuracy(), 0.88);
}

// The size and the place of the drawing don't matter
TEST_F(MnistTrainingTest, RecognizesDrawings) {
    EXPECT_GT(drawingAccuracy(10, 0, 0), 0.85);
    EXPECT_GT(drawingAccuracy(4, 5, 160), 0.85);
    EXPECT_GT(drawingAccuracy(6, 110, 10), 0.85);
}
