// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#include "include/mnistcsvdataset.hpp"

#include <algorithm>
#include <charconv>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr double kMaxPixel = 255.0;

double normalizePixel(MnistCsvDataSet::Pixel_t aPixel) {
    return static_cast<double>(aPixel) / kMaxPixel;
}

bool startsWithNumber(const std::string& aLine) {
    return !aLine.empty() && aLine.front() >= '0' && aLine.front() <= '9';
}

// Reads the numbers of one line in turn
class LineParser {
 public:
    explicit LineParser(const std::string& aLine)
        : m_position(aLine.data())
        , m_end(aLine.data() + aLine.size()) {
        if (m_position != m_end && *(m_end - 1) == '\r') {
            --m_end;
        }
    }

    std::uint8_t next(int aMax) {
        if (!m_isFirst) {
            if (m_position == m_end) {
                throw std::runtime_error("too few values");
            }
            if (*m_position != MnistCsvDataSet::kMnistCsvDelimiter) {
                throw std::runtime_error("wrong delimiter");
            }
            ++m_position;
        }
        m_isFirst = false;

        int value = 0;
        const auto [end, error] = std::from_chars(m_position, m_end, value);
        if (error != std::errc()) {
            throw std::runtime_error("not a number");
        }
        if (value < 0 || value > aMax) {
            throw std::runtime_error(
                "value out of range: " + std::to_string(value));
        }
        m_position = end;
        return static_cast<std::uint8_t>(value);
    }

    void finish() const {
        if (m_position != m_end) {
            throw std::runtime_error("too many values");
        }
    }

 private:
    const char* m_position;
    const char* m_end;
    bool m_isFirst = true;
};

MnistCsvDataSet::Entry_t parseLine(const std::string& aLine) {
    constexpr int kMaxLabel =
        static_cast<int>(MnistCsvDataSet::kMnistNumClasses) - 1;

    LineParser parser(aLine);
    MnistCsvDataSet::Entry_t entry{};
    entry.first = parser.next(kMaxLabel);
    for (auto& pixel : entry.second) {
        pixel = parser.next(static_cast<int>(kMaxPixel));
    }
    parser.finish();
    return entry;
}
}  // namespace

MnistCsvDataSet::MnistCsvDataSet(const std::string& aCsvPath) {
    std::ifstream file(aCsvPath);
    if (!file.is_open()) {
        m_error = "unable to open the file";
        return;
    }

    std::string line;
    for (std::size_t number = 1; std::getline(file, line); ++number) {
        if (number == 1 && !startsWithNumber(line)) {
            continue;  // Header
        }
        try {
            m_data.push_back(parseLine(line));
        } catch (const std::runtime_error& e) {
            m_error = "line " + std::to_string(number) + ": " + e.what();
            m_data.clear();
            return;
        }
    }

    if (m_data.empty()) {
        m_error = "there are no images in the file";
    }
}

std::size_t MnistCsvDataSet::size() const noexcept {
    return m_data.size();
}

const MnistCsvDataSet::Entry_t& MnistCsvDataSet::operator[](
        std::size_t aIndex) const noexcept {
    return m_data[aIndex];
}

const MnistCsvDataSet::Entry_t& MnistCsvDataSet::at(std::size_t aIndex) const {
    return m_data.at(aIndex);
}

bool MnistCsvDataSet::isLoaded() const noexcept {
    return m_error.empty();
}

const std::string& MnistCsvDataSet::error() const noexcept {
    return m_error;
}

Samples MnistCsvDataSet::samples(std::size_t aLimit) const {
    Samples result;
    result.count = aLimit == 0 ? size() : std::min(aLimit, size());
    result.inputSize = kMnistImageSize;
    result.targetSize = kMnistNumClasses;
    result.read = [this](std::size_t aIndex, double* aInput, double* aTarget) {
        const Entry_t& entry = m_data[aIndex];
        std::transform(entry.second.begin(), entry.second.end(), aInput,
                       normalizePixel);
        std::fill(aTarget, aTarget + kMnistNumClasses, 0.0);
        aTarget[entry.first] = 1.0;
    };
    return result;
}

std::vector<double> MnistCsvDataSet::normalize(const Image_t& aImage) {
    std::vector<double> result(aImage.size());
    std::transform(aImage.begin(), aImage.end(), result.begin(),
                   normalizePixel);
    return result;
}
