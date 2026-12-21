#include "storm-gamebased-ar/abstraction/BottomStateResult.h"
#include "storm/dd/sylvan/InternalSylvanBdd.h"

namespace storm::gbar {
namespace abstraction {

BottomStateResult::BottomStateResult(storm::dd::Bdd const& states, storm::dd::Bdd const& transitions) : states(states), transitions(transitions) {
    // Intentionally left empty.
}
}  // namespace abstraction
}  // namespace storm::gbar
