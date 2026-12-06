#pragma once

#include "storm-gamebased-ar/abstraction/SymbolicQualitativeResult.h"
#include "storm/utility/graph.h"

namespace storm::gbar {
namespace abstraction {

class SymbolicQualitativeGameResult : public storm::utility::graph::SymbolicGameProb01Result, public SymbolicQualitativeResult {
   public:
    SymbolicQualitativeGameResult() = default;

    SymbolicQualitativeGameResult(storm::utility::graph::SymbolicGameProb01Result const& prob01Result);

    virtual storm::dd::Bdd const& getStates() const override;
};

}  // namespace abstraction
}  // namespace storm::gbar
