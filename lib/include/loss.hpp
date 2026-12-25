// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_LOSS_HPP_
#define LIB_INCLUDE_LOSS_HPP_

#include <cstddef>
#include <string>
#include <vector>

// What the network tries to make smaller. A loss goes with the function that
// turns the sums of the output layer into answers, because only together they
// give simple and stable gradients. Objects have no state.
class Loss {
 public:
    Loss() = default;
    virtual ~Loss() = default;

    Loss(const Loss&) = delete;
    Loss& operator=(const Loss&) = delete;
    Loss(Loss&&) = delete;
    Loss& operator=(Loss&&) = delete;

    // The name in files and on the command line
    virtual const char* name() const noexcept = 0;

    // Turns the sums of the output layer for one sample into its answer
    virtual void toAnswer(float* aValues, std::size_t aSize) const noexcept = 0;

    // Returns the loss of one sample. Writes to aDeltas minus its derivatives
    // by the sums that toAnswer() got.
    virtual double compute(const float* aAnswer, const float* aTarget,
                           float* aDeltas,
                           std::size_t aSize) const noexcept = 0;
};

// Throws std::invalid_argument if there is no loss with this name
const Loss& findLoss(const std::string& aName);

std::vector<std::string> lossNames();

#endif  // LIB_INCLUDE_LOSS_HPP_
