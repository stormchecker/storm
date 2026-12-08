#pragma once

#include "storm-gamebased-ar/abstraction/StateSet.h"

#include "storm/dd/Bdd.h"

namespace storm::gbar {
namespace abstraction {

class SymbolicStateSet : public StateSet {
   public:
    SymbolicStateSet(storm::dd::Bdd const& states);

    virtual bool isSymbolic() const override;

    storm::dd::Bdd const& getStates() const;

   private:
    storm::dd::Bdd states;
};

}  // namespace abstraction
}  // namespace storm::gbar
