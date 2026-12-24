// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "include/mnistcsvdataset.hpp"
#include "include/testfiles.hpp"

class MnistCsvDataSetFixtureBase : public ::testing::Test {
 public:
    static constexpr MnistCsvDataSet::Label_t kTestLabelValue = 5;
    static constexpr MnistCsvDataSet::Pixel_t kTestPixelValue = 150;
    static constexpr char kDefaultDelimiter =
        MnistCsvDataSet::kMnistCsvDelimiter;
    static constexpr std::size_t kImageSize =
        MnistCsvDataSet::kMnistImageSize;
    static constexpr char kTestFileName[] = "temp_mnist_dataset.csv";

    static MnistCsvDataSet getDataset() {
        return MnistCsvDataSet(csvPath);
    }

    static inline std::string csvPath;

 protected:
    // cppcheck-suppress unusedFunction
    static void TearDownTestSuite() {
        if (!csvPath.empty()) {
            std::remove(csvPath.c_str());
        }
    }

    static std::string generateCsvLine(
        MnistCsvDataSet::Label_t aLabel,
        MnistCsvDataSet::Pixel_t aPixel,
        char aDelimiter,
        std::size_t aCount) {
        std::ostringstream oss;
        oss << static_cast<int>(aLabel) << aDelimiter;
        for (std::size_t i = 0; i < aCount; ++i) {
            if (i != 0) {
                oss << aDelimiter;
            }

            oss << static_cast<int>(aPixel);
        }
        return oss.str();
    }

    static std::string createTempCsvFile(
        const std::vector<std::string>& aLines) {
        std::ofstream out(kTestFileName);
        out << "MNIST CSV HEADER LINE (shouldn't be processed)\n";
        for (const auto& line : aLines) {
            out << line << "\n";
        }
        out.close();
        return std::string(kTestFileName);
    }
};

// Fixture for valid dataset
class MnistCsvDataSetValidFixture : public MnistCsvDataSetFixtureBase {
 protected:
    // cppcheck-suppress unusedFunction
    static void SetUpTestSuite() {
        csvPath = createTempCsvFile({
            generateCsvLine(kTestLabelValue, kTestPixelValue,
                            kDefaultDelimiter, kImageSize),
            generateCsvLine(kTestLabelValue, kTestPixelValue,
                            kDefaultDelimiter, kImageSize),
            generateCsvLine(kTestLabelValue, kTestPixelValue,
                            kDefaultDelimiter, kImageSize),
            generateCsvLine(kTestLabelValue, kTestPixelValue,
                            kDefaultDelimiter, kImageSize),
            generateCsvLine(kTestLabelValue, kTestPixelValue,
                            kDefaultDelimiter, kImageSize)
        });
    }
};

// Fixture for invalid pixel value (e.g., 300)
class MnistCsvDataSetInvalidPixelFixture :
                        public MnistCsvDataSetFixtureBase {
 protected:
    static void SetUpTestSuite() {
        std::ostringstream oss;
        oss << static_cast<int>(kTestLabelValue) << kDefaultDelimiter;
        for (size_t i = 0; i < kImageSize; ++i) {
            if (i != 0) {
                oss << kDefaultDelimiter;
            }

            // Insert incorrect value into position 10
            oss << ((i == 10) ? 300 : 0);
        }
        csvPath = createTempCsvFile({oss.str()});
    }
};

// Fixture for invalid delimiter
class MnistCsvDataSetInvalidDelimiterFixture :
                        public MnistCsvDataSetFixtureBase {
 protected:
    static constexpr char kWrongDelimiter = '@';

    static void SetUpTestSuite() {
        csvPath = createTempCsvFile({
            generateCsvLine(kTestLabelValue, kTestPixelValue,
                            kWrongDelimiter, kImageSize)
        });
    }
};

// Fixture for too few pixels
class MnistCsvDataSetTooFewPixelsFixture : public MnistCsvDataSetFixtureBase {
 protected:
    static constexpr std::size_t kWrongImageSize = kImageSize - 1;

    static void SetUpTestSuite() {
        csvPath = createTempCsvFile({
            generateCsvLine(kTestLabelValue, kTestPixelValue,
                            kDefaultDelimiter, kWrongImageSize)
        });
    }
};

// Fixture for too many pixels
class MnistCsvDataSetTooManyPixelsFixture : public MnistCsvDataSetFixtureBase {
 protected:
    static constexpr std::size_t kWrongImageSize = kImageSize + 1;

    static void SetUpTestSuite() {
        csvPath = createTempCsvFile({
            generateCsvLine(kTestLabelValue, kTestPixelValue,
                            kDefaultDelimiter, kWrongImageSize)
        });
    }
};

// Fixture for wrong label > 9
class MnistCsvDataSetWrongLabelFixture : public MnistCsvDataSetFixtureBase {
 protected:
    static constexpr MnistCsvDataSet::Label_t kWrongTestLabelValue = 10;

    static void SetUpTestSuite() {
        csvPath = createTempCsvFile({
            generateCsvLine(kWrongTestLabelValue, kTestPixelValue,
                            kDefaultDelimiter, kImageSize)
        });
    }
};

TEST_F(MnistCsvDataSetValidFixture, ValidCsv_IsOpen) {
    const auto dataset = getDataset();

    ASSERT_TRUE(dataset.isLoaded());
}

TEST_F(MnistCsvDataSetValidFixture, ValidCsv_Size) {
    constexpr size_t expectedValue = 5;  // 5 lines in test file
    const auto dataset = getDataset();

    EXPECT_EQ(dataset.size(), expectedValue);
}

TEST_F(MnistCsvDataSetValidFixture, ValidCsv_Label) {
    const auto dataset = getDataset();

    ASSERT_EQ(dataset.at(0).first, kTestLabelValue);
}

TEST_F(MnistCsvDataSetValidFixture, ValidCsv_Image) {
    const auto dataset = getDataset();
    const auto& image = dataset.at(0).second;

    for (const auto pixel : image) {
        EXPECT_EQ(pixel, kTestPixelValue);
    }
}

TEST_F(MnistCsvDataSetValidFixture, ValidCsv_At_Label) {
    const auto dataset = getDataset();

    EXPECT_EQ(dataset.at(0).first, kTestLabelValue);
}

TEST_F(MnistCsvDataSetValidFixture, ValidCsv_At_Image) {
    const auto dataset = getDataset();
    const auto& image = dataset.at(0).second;

    for (const auto pixel : image) {
        EXPECT_EQ(pixel, kTestPixelValue);
    }
}

TEST_F(MnistCsvDataSetInvalidPixelFixture,
       InvalidCsv_InvalidPixelValue_ShouldFail) {
    const auto dataset = getDataset();

    ASSERT_FALSE(dataset.isLoaded());
}

TEST_F(MnistCsvDataSetInvalidDelimiterFixture,
       InvalidCsv_InvalidDelimiter_ShouldFail) {
    const auto dataset = getDataset();

    ASSERT_FALSE(dataset.isLoaded());
}

TEST_F(MnistCsvDataSetTooFewPixelsFixture,
       InvalidCsv_TooFewPixels_ShouldFail) {
    const auto dataset = getDataset();

    ASSERT_FALSE(dataset.isLoaded());
}

TEST_F(MnistCsvDataSetTooManyPixelsFixture,
       InvalidCsv_TooManyPixels_ShouldFail) {
    const auto dataset = getDataset();

    ASSERT_FALSE(dataset.isLoaded());
}

TEST_F(MnistCsvDataSetWrongLabelFixture,
       InvalidCsv_WrongLabelValue_ShouldFail) {
    const auto dataset = getDataset();

    ASSERT_FALSE(dataset.isLoaded());
}

class MnistCsvDataSetFileTest : public TempDirTest {
 protected:
    // A line with the given label and all pixels but the first one black
    static std::string line(int aLabel, int aFirstPixel) {
        std::string result =
            std::to_string(aLabel) + ',' + std::to_string(aFirstPixel);
        for (std::size_t i = 1; i < MnistCsvDataSet::kMnistImageSize; ++i) {
            result += ",0";
        }
        return result;
    }
};

TEST_F(MnistCsvDataSetFileTest, HeaderIsOptional) {
    const auto text = line(3, 1) + '\n' + line(4, 2) + '\n';

    const MnistCsvDataSet without(write("without.csv", text));
    const MnistCsvDataSet with(write("with.csv", "label,1x1,1x2\n" + text));

    ASSERT_EQ(without.size(), 2U);
    ASSERT_EQ(with.size(), 2U);
    EXPECT_EQ(without[0], with[0]);
    EXPECT_EQ(without[1].first, 4);
}

TEST_F(MnistCsvDataSetFileTest, WindowsLineEnds) {
    const MnistCsvDataSet dataset(write("dos.csv",
        "label\r\n" + line(3, 1) + "\r\n" + line(4, 2) + "\r\n"));

    EXPECT_EQ(dataset.size(), 2U) << dataset.error();
}

TEST_F(MnistCsvDataSetFileTest, Errors) {
    const auto errorOf = [this](const std::string& aText) {
        const MnistCsvDataSet dataset(write("wrong.csv", aText));
        EXPECT_FALSE(dataset.isLoaded());
        EXPECT_EQ(dataset.size(), 0U);
        return dataset.error();
    };

    EXPECT_FALSE(MnistCsvDataSet(path("missing.csv")).isLoaded());
    EXPECT_EQ(errorOf(""), "there are no images in the file");
    EXPECT_EQ(errorOf("label\n"), "there are no images in the file");
    EXPECT_EQ(errorOf(line(1, 1) + "\n1,2"), "line 2: too few values");
    EXPECT_EQ(errorOf(line(1, 1) + ",5"), "line 1: too many values");
    EXPECT_EQ(errorOf(line(1, 256)), "line 1: value out of range: 256");
    EXPECT_EQ(errorOf(line(1, -1)), "line 1: value out of range: -1");
    EXPECT_EQ(errorOf("5,a"), "line 1: not a number");
    EXPECT_EQ(errorOf("5@1"), "line 1: wrong delimiter");
}

TEST_F(MnistCsvDataSetFileTest, Samples) {
    const MnistCsvDataSet dataset(
        write("images.csv", line(3, 255) + '\n' + line(9, 51) + '\n'));

    const Samples samples = dataset.samples();
    ASSERT_EQ(samples.count, 2U);
    EXPECT_EQ(dataset.samples(1).count, 1U);
    EXPECT_EQ(dataset.samples(5).count, 2U);

    std::vector<double> input(samples.inputSize, -1.0);
    std::vector<double> target(samples.targetSize, -1.0);
    samples.read(1, input.data(), target.data());

    EXPECT_DOUBLE_EQ(input[0], 0.2);
    EXPECT_DOUBLE_EQ(input[1], 0.0);
    EXPECT_EQ(target, (std::vector<double>{0, 0, 0, 0, 0, 0, 0, 0, 0, 1}));
    EXPECT_EQ(MnistCsvDataSet::normalize(dataset[1].second), input);
}
