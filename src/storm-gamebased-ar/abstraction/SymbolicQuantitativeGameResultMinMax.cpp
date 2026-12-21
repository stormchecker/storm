#include "storm-gamebased-ar/abstraction/SymbolicQuantitativeGameResultMinMax.h"
#include "storm/dd/sylvan/InternalSylvanBdd.h"

namespace storm::gbar {
namespace abstraction {

template<typename ValueType>
SymbolicQuantitativeGameResultMinMax<ValueType>::SymbolicQuantitativeGameResultMinMax(SymbolicQuantitativeGameResult<ValueType> const& min,
                                                                                      SymbolicQuantitativeGameResult<ValueType> const& max)
    : min(min), max(max) {
    // Intentionally left empty.
}

}  // namespace abstraction
}  // namespace storm::gbar
