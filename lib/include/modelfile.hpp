// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_MODELFILE_HPP_
#define LIB_INCLUDE_MODELFILE_HPP_

#include <string>

#include "include/perceptron.hpp"

// Trained networks in JSON files:
//
//   {
//     "architecture": [784, 128, 10],
//     "activation": {"hidden": "relu", "output": "softmax"},
//     "layers": [{"neurons": [{"bias": 0.1, "weights": [0.2, ...]}, ...]}]
//   }
//
// Files made before version 0.7 have no "activation": all their neurons are
// sigmoids. Both functions throw std::runtime_error with a readable text.
namespace modelfile {

// Replaces the file if it exists
void save(const std::string& aFileName, const Perceptron& aNetwork);

Perceptron load(const std::string& aFileName);

}  // namespace modelfile

#endif  // LIB_INCLUDE_MODELFILE_HPP_
