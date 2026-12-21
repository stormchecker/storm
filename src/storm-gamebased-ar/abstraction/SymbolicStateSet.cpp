#include "storm-gamebased-ar/abstraction/SymbolicStateSet.h"
#include "storm/dd/sylvan/InternalSylvanBdd.h"

namespace storm::gbar {
namespace abstraction {

SymbolicStateSet::SymbolicStateSet(storm::dd::Bdd const& states) : states(states) {
    // Intentionally left empty.
}

bool SymbolicStateSet::isSymbolic() const {
    return true;
}

storm::dd::Bdd const& SymbolicStateSet::getStates() const {
    return states;
}

}  // namespace abstraction
}  // namespace storm::gbar
