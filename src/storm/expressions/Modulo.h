#pragma once

#include <cmath>
#include <cstdint>

#include "storm/exceptions/InvalidArgumentException.h"
#include "storm/utility/macros.h"

namespace storm::expressions {

// PRISM modulo is nonnegative, including for negative multiples of the divisor.
inline int_fast64_t positiveModulo(int_fast64_t dividend, int_fast64_t divisor) {
    STORM_LOG_THROW(divisor > 0, storm::exceptions::InvalidArgumentException, "Modulo requires a positive divisor, got " << divisor << ".");
    auto remainder = dividend % divisor;
    return remainder < 0 ? remainder + divisor : remainder;
}

inline double positiveModulo(double dividend, double divisor) {
    STORM_LOG_THROW(divisor > 0, storm::exceptions::InvalidArgumentException, "Modulo requires a positive divisor, got " << divisor << ".");
    auto remainder = std::fmod(dividend, divisor);
    return remainder < 0 ? remainder + divisor : remainder;
}

}  // namespace storm::expressions
