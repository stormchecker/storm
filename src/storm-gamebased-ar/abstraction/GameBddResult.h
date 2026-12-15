#pragma once

#include "storm/dd/Bdd.h"

namespace storm::gbar {
namespace abstraction {

struct GameBddResult {
    GameBddResult();
    GameBddResult(storm::dd::Bdd const& gameBdd, uint_fast64_t numberOfPlayer2Variables);

    storm::dd::Bdd bdd;
    uint_fast64_t numberOfPlayer2Variables;
};

}  // namespace abstraction
}  // namespace storm::gbar
