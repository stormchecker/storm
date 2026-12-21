#include "storm-gamebased-ar/abstraction/StateSet.h"
#include "storm-gamebased-ar/abstraction/SymbolicStateSet.h"
#include "storm/dd/sylvan/InternalSylvanBdd.h"

namespace storm::gbar {
namespace abstraction {

bool StateSet::isSymbolic() const {
    return false;
}

SymbolicStateSet const& StateSet::asSymbolicStateSet() const {
    return static_cast<SymbolicStateSet const&>(*this);
}

SymbolicStateSet& StateSet::asSymbolicStateSet() {
    return static_cast<SymbolicStateSet&>(*this);
}

}  // namespace abstraction
}  // namespace storm::gbar
