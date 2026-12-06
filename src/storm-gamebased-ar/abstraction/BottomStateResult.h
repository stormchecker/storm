#pragma once

#include "storm/dd/Bdd.h"

namespace storm::gbar {
namespace abstraction {

struct BottomStateResult {
   public:
    BottomStateResult(storm::dd::Bdd const& states, storm::dd::Bdd const& transitions);

    storm::dd::Bdd states;
    storm::dd::Bdd transitions;
};

}  // namespace abstraction
}  // namespace storm::gbar
