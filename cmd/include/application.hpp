// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#ifndef CMD_INCLUDE_APPLICATION_HPP_
#define CMD_INCLUDE_APPLICATION_HPP_

#include <string>
#include <vector>

#include "include/mnistcsvdataset.hpp"
#include "include/perceptron.hpp"

namespace boost {
namespace program_options {
class variables_map;
}  // namespace program_options
}  // namespace boost

namespace po = boost::program_options;

class Application {
 public:
    Application() = delete;

    // Returns EXIT_SUCCESS or EXIT_FAILURE, the reason goes to the log
    static int run(int aArgc, const char* const aArgv[]);

 private:
    static void execute(int aArgc, const char* const aArgv[]);
    static void train(const po::variables_map& aVm);
    static void recognize(const po::variables_map& aVm);

    static std::string requiredValue(const po::variables_map& aVm,
                                     const std::string& aKey);
    static TrainingOptions trainingOptions(const po::variables_map& aVm);
    static Neuron::ActivationFunction parseActivation(const std::string& aName);
    static std::vector<std::size_t> parseHiddenLayers(
        const std::string& aInput);
    static std::string join(const std::vector<std::size_t>& aValues);
    static void checkLoaded(const MnistCsvDataSet& aDataSet,
                            const std::string& aFileName);
    static std::string percent(const Evaluation& aEvaluation);
};

#endif  // CMD_INCLUDE_APPLICATION_HPP_
