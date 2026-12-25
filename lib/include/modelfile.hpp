// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_MODELFILE_HPP_
#define LIB_INCLUDE_MODELFILE_HPP_

#include <string>

#include "include/network.hpp"

// Trained networks in JSON files:
//
//   {
//     "architecture": [784, 128, 10],
//     "activations": ["tanh"],
//     "loss": "cross-entropy",
//     "layers": [{"neurons": [{"bias": 0.1, "weights": [0.2, ...]}, ...]}]
//   }
//
// Older files load too. Version 0.7 wrote one function for all hidden layers
// and one for the output: "activation": {"hidden": "relu", "output":
// "softmax"}. Before it there were only sigmoids and nothing was written.
//
// Both functions throw std::runtime_error with a readable text.
namespace modelfile {

// Replaces the file if it exists
void save(const std::string& aFileName, const Network& aNetwork);

Network load(const std::string& aFileName);

}  // namespace modelfile

#endif  // LIB_INCLUDE_MODELFILE_HPP_
