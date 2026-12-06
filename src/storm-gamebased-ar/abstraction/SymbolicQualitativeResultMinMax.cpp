#include "storm-gamebased-ar/abstraction/SymbolicQualitativeResultMinMax.h"
#include "storm/dd/sylvan/InternalSylvanBdd.h"

#include "storm-gamebased-ar/abstraction/QualitativeResult.h"

namespace storm::gbar {
namespace abstraction {

bool SymbolicQualitativeResultMinMax::isSymbolic() const {
    return true;
}

SymbolicQualitativeResult const& SymbolicQualitativeResultMinMax::getProb0Min() const {
    return getProb0(storm::OptimizationDirection::Minimize);
}

SymbolicQualitativeResult const& SymbolicQualitativeResultMinMax::getProb1Min() const {
    return getProb1(storm::OptimizationDirection::Minimize);
}

SymbolicQualitativeResult const& SymbolicQualitativeResultMinMax::getProb0Max() const {
    return getProb0(storm::OptimizationDirection::Maximize);
}

SymbolicQualitativeResult const& SymbolicQualitativeResultMinMax::getProb1Max() const {
    return getProb1(storm::OptimizationDirection::Maximize);
}

}  // namespace abstraction
}  // namespace storm::gbar
