#include "storm-gamebased-ar/abstraction/SymbolicQualitativeGameResult.h"
#include "storm/dd/sylvan/InternalSylvanBdd.h"

namespace storm::gbar {
namespace abstraction {

SymbolicQualitativeGameResult::SymbolicQualitativeGameResult(storm::utility::graph::SymbolicGameProb01Result const& prob01Result)
    : storm::utility::graph::SymbolicGameProb01Result(prob01Result) {
    // Intentionally left empty.
}

storm::dd::Bdd const& SymbolicQualitativeGameResult::getStates() const {
    return this->getPlayer1States();
}
}  // namespace abstraction
}  // namespace storm::gbar
