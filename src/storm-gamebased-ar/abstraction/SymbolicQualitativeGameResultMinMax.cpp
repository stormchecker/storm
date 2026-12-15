#include "storm-gamebased-ar/abstraction/SymbolicQualitativeGameResultMinMax.h"

namespace storm::gbar {
namespace abstraction {

SymbolicQualitativeResult const& SymbolicQualitativeGameResultMinMax::getProb0(storm::OptimizationDirection const& dir) const {
    if (dir == storm::OptimizationDirection::Minimize) {
        return prob0Min;
    } else {
        return prob0Max;
    }
}

SymbolicQualitativeResult const& SymbolicQualitativeGameResultMinMax::getProb1(storm::OptimizationDirection const& dir) const {
    if (dir == storm::OptimizationDirection::Minimize) {
        return prob1Min;
    } else {
        return prob1Max;
    }
}

}  // namespace abstraction
}  // namespace storm::gbar
