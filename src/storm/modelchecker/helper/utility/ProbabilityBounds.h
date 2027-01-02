#pragma once

#include <optional>

#include "storm/adapters/RationalNumberAdapter.h"
#include "storm/logic/Bound.h"

namespace storm::modelchecker::helper {

// Compare the exact threshold before converting it to the solver's value type.
inline std::optional<bool> getTrivialProbabilityResult(storm::logic::Bound const& bound) {
    auto const threshold = bound.evaluateThresholdAsRational();
    if (threshold < 0) {
        return bound.isLowerBound();
    }
    if (threshold > 1) {
        return !bound.isLowerBound();
    }
    return std::nullopt;
}

}  // namespace storm::modelchecker::helper
