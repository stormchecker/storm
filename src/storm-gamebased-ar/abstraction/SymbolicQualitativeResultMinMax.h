#pragma once

#include "storm/solver/OptimizationDirection.h"

#include "storm-gamebased-ar/abstraction/QualitativeResultMinMax.h"

namespace storm {
namespace dd {
class Bdd;
}
}  // namespace storm

namespace storm::gbar {
namespace abstraction {
class SymbolicQualitativeResult;

class SymbolicQualitativeResultMinMax : public QualitativeResultMinMax {
   public:
    SymbolicQualitativeResultMinMax() = default;

    virtual bool isSymbolic() const override;

    SymbolicQualitativeResult const& getProb0Min() const;
    SymbolicQualitativeResult const& getProb1Min() const;
    SymbolicQualitativeResult const& getProb0Max() const;
    SymbolicQualitativeResult const& getProb1Max() const;

    virtual SymbolicQualitativeResult const& getProb0(storm::OptimizationDirection const& dir) const = 0;
    virtual SymbolicQualitativeResult const& getProb1(storm::OptimizationDirection const& dir) const = 0;
};
}  // namespace abstraction
}  // namespace storm::gbar
