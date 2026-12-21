#pragma once

#include "storm-gamebased-ar/abstraction/SymbolicQualitativeResult.h"

#include "storm/dd/Bdd.h"

namespace storm::gbar {
namespace abstraction {

class SymbolicQualitativeMdpResult : public SymbolicQualitativeResult {
   public:
    SymbolicQualitativeMdpResult() = default;

    SymbolicQualitativeMdpResult(storm::dd::Bdd const& states);

    virtual storm::dd::Bdd const& getStates() const override;

    storm::dd::Bdd states;
};

}  // namespace abstraction
}  // namespace storm::gbar
