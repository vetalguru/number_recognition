// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_MNISTCSVDATASET_HPP_
#define LIB_INCLUDE_MNISTCSVDATASET_HPP_

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "include/perceptron.hpp"

// Images and labels from a CSV file: a label from 0 to 9 and 784 pixels from
// 0 to 255 in each line. A first line that doesn't start with a number is a
// header. The data doesn't change after loading, so any number of threads may
// read it.
class MnistCsvDataSet final {
 public:
    static constexpr std::size_t kMnistImageWidth = 28;
    static constexpr std::size_t kMnistImageHeight = 28;
    static constexpr std::size_t kMnistImageSize =
        kMnistImageWidth * kMnistImageHeight;
    static constexpr std::size_t kMnistNumClasses = 10;
    static constexpr char kMnistCsvDelimiter = ',';

    using Image_t = std::array<std::uint8_t, kMnistImageSize>;
    using Label_t = std::uint8_t;
    using Pixel_t = std::uint8_t;
    using Entry_t = std::pair<Label_t, Image_t>;
    using container_type = std::vector<Entry_t>;

    explicit MnistCsvDataSet(const std::string& aCsvPath);

    MnistCsvDataSet(const MnistCsvDataSet& aOther) = delete;
    MnistCsvDataSet& operator=(const MnistCsvDataSet& aOther) = delete;

    MnistCsvDataSet(MnistCsvDataSet&& aOther) = delete;
    MnistCsvDataSet& operator=(MnistCsvDataSet&& aOther) = delete;

    ~MnistCsvDataSet() = default;

    std::size_t size() const noexcept;
    const Entry_t& operator[](std::size_t aIndex) const noexcept;
    const Entry_t& at(std::size_t aIndex) const;

    // False if the file is missing, empty or has a wrong line
    bool isLoaded() const noexcept;
    // What went wrong, empty if the file is loaded
    const std::string& error() const noexcept;

    // The first aLimit samples for the network, all of them for 0. The pixels
    // are scaled to 0..1. The data set must outlive the result.
    Samples samples(std::size_t aLimit = 0) const;

    // The input of the network for the image
    static std::vector<double> normalize(const Image_t& aImage);

 private:
    container_type m_data;
    std::string m_error;
};

#endif  // LIB_INCLUDE_MNISTCSVDATASET_HPP_
