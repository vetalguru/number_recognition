// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>  // NOLINT(build/c++17)
#include <string>
#include <vector>

#include "include/application.hpp"
#include "include/modelfile.hpp"
#include "include/testfiles.hpp"

class ApplicationTest : public TempDirTest {
 protected:
    ApplicationTest()
        : m_images(write("images.csv", easyImages(60)))
        , m_model(path("model.json"))
        , m_workDir(std::filesystem::current_path()) {
        std::filesystem::current_path(path(""));  // For the log file
    }

    ~ApplicationTest() override {
        std::filesystem::current_path(m_workDir);
    }

    // Returns the exit code and keeps what the application printed
    int run(const std::vector<std::string>& aArguments) {
        std::vector<const char*> argv{"numrec"};
        for (const auto& argument : aArguments) {
            argv.push_back(argument.c_str());
        }
        testing::internal::CaptureStdout();
        testing::internal::CaptureStderr();
        const int result =
            Application::run(static_cast<int>(argv.size()), argv.data());
        m_output = testing::internal::GetCapturedStdout();
        m_errors = testing::internal::GetCapturedStderr();
        return result;
    }

    int train(const std::vector<std::string>& aExtra) {
        std::vector<std::string> arguments{"-m", "training", "-t", m_images,
            "-c", m_images, "-o", m_model};
        arguments.insert(arguments.end(), aExtra.begin(), aExtra.end());
        return run(arguments);
    }

    int recognize(const std::string& aData, const std::string& aModel,
                  const std::string& aResult) {
        return run({"-m", "recognition", "-d", aData, "-p", aModel,
                    "-r", aResult});
    }

    static bool contains(const std::string& aText, const std::string& aPart) {
        return aText.find(aPart) != std::string::npos;
    }

    std::string m_images;
    std::string m_model;
    std::string m_output;
    std::string m_errors;

 private:
    std::filesystem::path m_workDir;
};

TEST_F(ApplicationTest, Help) {
    EXPECT_EQ(run({"--help"}), EXIT_SUCCESS);
    EXPECT_TRUE(contains(m_output, "--hidden-layers"));
}

TEST_F(ApplicationTest, Version) {
    EXPECT_EQ(run({"--version"}), EXIT_SUCCESS);
    EXPECT_TRUE(contains(m_output, "0."));
}

TEST_F(ApplicationTest, TrainsAndRecognizes) {
    ASSERT_EQ(train({"-s", "16", "-e", "20"}), EXIT_SUCCESS) << m_errors;
    EXPECT_TRUE(contains(m_output, "Accuracy: 100.00% (60 of 60)"))
        << m_output;
    EXPECT_TRUE(contains(m_output, "Model saved to " + m_model));

    const auto result = path("result.txt");
    ASSERT_EQ(recognize(m_images, m_model, result), EXIT_SUCCESS) << m_errors;
    EXPECT_TRUE(contains(m_output, "Matches: 60 of 60"));
    EXPECT_TRUE(contains(read(result), "Expected: 3\tPredicted: 3\n"));
}

TEST_F(ApplicationTest, TrainingIsRepeatable) {
    ASSERT_EQ(train({"-s", "8", "-e", "2"}), EXIT_SUCCESS);
    const auto first = read(m_model);
    std::filesystem::remove(m_model);
    ASSERT_EQ(train({"-s", "8", "-e", "2", "--threads", "3"}), EXIT_SUCCESS);
    EXPECT_EQ(read(m_model), first);
    std::filesystem::remove(m_model);
    ASSERT_EQ(train({"-s", "8", "-e", "2", "--seed", "2"}), EXIT_SUCCESS);
    EXPECT_NE(read(m_model), first);
}

TEST_F(ApplicationTest, SigmoidLayers) {
    ASSERT_EQ(train({"-s", "8,7", "-e", "1", "-a", "sigmoid"}), EXIT_SUCCESS);

    const Perceptron network = modelfile::load(m_model);

    EXPECT_EQ(network.hiddenFunction(), Neuron::ActivationFunction::SIGMOID);
    EXPECT_EQ(network.architecture(),
              (std::vector<std::size_t>{784, 8, 7, 10}));
}

TEST_F(ApplicationTest, WrongCommandLine) {
    const std::vector<std::vector<std::string>> cases{
        {}, {"--unknown"}, {"-m", "dance"}, {"-m", "training"},
        {"-m", "recognition"}};
    for (const auto& arguments : cases) {
        EXPECT_EQ(run(arguments), EXIT_FAILURE);
        EXPECT_FALSE(m_errors.empty());
    }
}

TEST_F(ApplicationTest, WrongTrainingOptions) {
    const std::vector<std::vector<std::string>> cases{
        {"-e", "0"}, {"-e", "101"}, {"-e", "many"}, {"-l", "0"},
        {"-l", "1.5"}, {"-l", "nan"}, {"-b", "0"}, {"--threads", "-1"},
        {"-a", "tanh"}, {"-s", ""}, {"-s", "0"}, {"-s", "-5"}, {"-s", "8,"},
        {"-s", "8;7"}, {"-s", "99999999999999999999"}};
    for (const auto& arguments : cases) {
        EXPECT_EQ(train(arguments), EXIT_FAILURE)
            << arguments[0] << ' ' << arguments[1];
        EXPECT_FALSE(m_errors.empty());
        EXPECT_FALSE(std::filesystem::exists(m_model));
    }
}

TEST_F(ApplicationTest, DoesNotReplaceTheModel) {
    write("model.json", "precious");

    EXPECT_EQ(train({"-s", "8", "-e", "1"}), EXIT_FAILURE);
    EXPECT_EQ(read(m_model), "precious");
}

TEST_F(ApplicationTest, WrongFiles) {
    const auto wrongData = write("wrong.csv", "label\n1,2,3\n");
    const auto wrongModel = path("small.json");
    modelfile::save(wrongModel, Perceptron({2, 2}));
    ASSERT_EQ(train({"-s", "8", "-e", "1"}), EXIT_SUCCESS);
    const auto result = path("result.txt");

    EXPECT_EQ(run({"-m", "training", "-t", path("none"), "-c", m_images,
                   "-o", path("new")}), EXIT_FAILURE);
    EXPECT_EQ(run({"-m", "training", "-t", m_images, "-c", path("none"),
                   "-o", path("new")}), EXIT_FAILURE);
    EXPECT_EQ(recognize(wrongData, m_model, result), EXIT_FAILURE);
    EXPECT_TRUE(contains(m_errors, "line 2"));
    EXPECT_EQ(recognize(m_images, wrongModel, result), EXIT_FAILURE);
    EXPECT_EQ(recognize(m_images, path("none"), result), EXIT_FAILURE);
    EXPECT_EQ(recognize(m_images, m_model, path("none/result")),
              EXIT_FAILURE);
}
