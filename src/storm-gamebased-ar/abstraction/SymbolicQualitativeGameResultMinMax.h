#pragma once

#include "storm-gamebased-ar/abstraction/SymbolicQualitativeGameResult.h"
#include "storm-gamebased-ar/abstraction/SymbolicQualitativeResultMinMax.h"

namespace storm::gbar {
namespace abstraction {

class SymbolicQualitativeGameResultMinMax : public SymbolicQualitativeResultMinMax {
   public:
    SymbolicQualitativeGameResultMinMax() = default;

    virtual SymbolicQualitativeResult const& getProb0(storm::OptimizationDirection const& dir) const override;
    virtual SymbolicQualitativeResult const& getProb1(storm::OptimizationDirection const& dir) const override;

    SymbolicQualitativeGameResult prob0Min;
    SymbolicQualitativeGameResult prob1Min;
    SymbolicQualitativeGameResult prob0Max;
    SymbolicQualitativeGameResult prob1Max;
};

}  // namespace abstraction
}  // namespace storm::gbar
