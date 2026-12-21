#pragma once

#include "storm-gamebased-ar/abstraction/SymbolicQualitativeMdpResult.h"
#include "storm-gamebased-ar/abstraction/SymbolicQualitativeResultMinMax.h"

namespace storm::gbar {
namespace abstraction {

class SymbolicQualitativeMdpResultMinMax : public SymbolicQualitativeResultMinMax {
   public:
    SymbolicQualitativeMdpResultMinMax() = default;

    virtual SymbolicQualitativeResult const& getProb0(storm::OptimizationDirection const& dir) const override;
    virtual SymbolicQualitativeResult const& getProb1(storm::OptimizationDirection const& dir) const override;

    SymbolicQualitativeMdpResult prob0Min;
    SymbolicQualitativeMdpResult prob1Min;
    SymbolicQualitativeMdpResult prob0Max;
    SymbolicQualitativeMdpResult prob1Max;
};

}  // namespace abstraction
}  // namespace storm::gbar
