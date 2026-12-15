#include "storm-gamebased-ar/abstraction/SymbolicQualitativeMdpResult.h"
#include "storm/dd/sylvan/InternalSylvanBdd.h"

namespace storm::gbar {
namespace abstraction {

SymbolicQualitativeMdpResult::SymbolicQualitativeMdpResult(storm::dd::Bdd const& states) : states(states) {
    // Intentionally left empty.
}

storm::dd::Bdd const& SymbolicQualitativeMdpResult::getStates() const {
    return states;
}

}  // namespace abstraction
}  // namespace storm::gbar
