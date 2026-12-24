// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef TESTS_INCLUDE_TESTFILES_HPP_
#define TESTS_INCLUDE_TESTFILES_HPP_

#include <gtest/gtest.h>

#include <filesystem>  // NOLINT(build/c++17)
#include <fstream>
#include <sstream>
#include <string>

#include "include/mnistcsvdataset.hpp"

// Gives each test an empty directory and removes it afterwards
class TempDirTest : public ::testing::Test {
 protected:
    TempDirTest() {
        const auto* test =
            ::testing::UnitTest::GetInstance()->current_test_info();
        std::string name = std::string("numrec_") + test->test_suite_name() +
                           "_" + test->name();
        for (char& symbol : name) {
            symbol = symbol == '/' ? '_' : symbol;
        }
        m_dir = std::filesystem::temp_directory_path() / name;
        std::filesystem::remove_all(m_dir);
        std::filesystem::create_directories(m_dir);
    }

    ~TempDirTest() override {
        std::error_code error;
        std::filesystem::remove_all(m_dir, error);
    }

    std::string path(const std::string& aName) const {
        return (m_dir / aName).string();
    }

    std::string write(const std::string& aName,
                      const std::string& aText) const {
        std::ofstream(path(aName)) << aText;
        return path(aName);
    }

    static std::string read(const std::string& aFileName) {
        std::ostringstream result;
        result << std::ifstream(aFileName).rdbuf();
        return result.str();
    }

    // Simple images the network learns at once: digit N is a bright row N
    static std::string easyImages(int aCount) {
        std::ostringstream result;
        result << "label,pixels\n";
        for (int i = 0; i < aCount; ++i) {
            const std::size_t digit =
                static_cast<std::size_t>(i) % MnistCsvDataSet::kMnistNumClasses;
            result << digit;
            for (std::size_t j = 0; j < MnistCsvDataSet::kMnistImageSize; ++j) {
                const bool isBright =
                    j / MnistCsvDataSet::kMnistImageWidth == digit;
                result << ',' << (isBright ? 255 - i % 50 : 0);
            }
            result << '\n';
        }
        return result.str();
    }

 private:
    std::filesystem::path m_dir;
};

#endif  // TESTS_INCLUDE_TESTFILES_HPP_
