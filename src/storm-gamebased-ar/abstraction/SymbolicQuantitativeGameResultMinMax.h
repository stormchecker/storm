#pragma once

#include "storm-gamebased-ar/abstraction/SymbolicQuantitativeGameResult.h"

namespace storm::gbar {
namespace abstraction {

template<typename ValueType>
class SymbolicQuantitativeGameResultMinMax {
   public:
    SymbolicQuantitativeGameResultMinMax() = default;

    SymbolicQuantitativeGameResultMinMax(SymbolicQuantitativeGameResult<ValueType> const& min, SymbolicQuantitativeGameResult<ValueType> const& max);

    SymbolicQuantitativeGameResult<ValueType> min;
    SymbolicQuantitativeGameResult<ValueType> max;
};

}  // namespace abstraction
}  // namespace storm::gbar
