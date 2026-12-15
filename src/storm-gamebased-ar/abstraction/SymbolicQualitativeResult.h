#pragma once

#include "storm-gamebased-ar/abstraction/QualitativeResult.h"
#include "storm/dd/sylvan/InternalSylvanBdd.h"

namespace storm {
namespace dd {
class Bdd;
}
}  // namespace storm

namespace storm::gbar {
namespace abstraction {

class SymbolicQualitativeResult : public QualitativeResult {
   public:
    virtual ~SymbolicQualitativeResult() = default;

    virtual storm::dd::Bdd const& getStates() const = 0;
};

}  // namespace abstraction
}  // namespace storm::gbar
