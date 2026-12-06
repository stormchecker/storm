#pragma once

#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/sylvan/InternalSylvanBdd.h"

namespace storm::gbar {
namespace abstraction {

template<typename ValueType>
class SymbolicQuantitativeGameResult {
   public:
    SymbolicQuantitativeGameResult() = default;

    SymbolicQuantitativeGameResult(storm::dd::Add<ValueType> const& values);
    SymbolicQuantitativeGameResult(boost::optional<std::pair<ValueType, ValueType>> const& initialStatesRange, storm::dd::Add<ValueType> const& values,
                                   boost::optional<storm::dd::Bdd> const& player1Strategy, boost::optional<storm::dd::Bdd> const& player2Strategy);

    bool hasPlayer1Strategy() const;

    storm::dd::Bdd const& getPlayer1Strategy() const;

    storm::dd::Bdd& getPlayer1Strategy();

    bool hasPlayer2Strategy() const;

    storm::dd::Bdd const& getPlayer2Strategy() const;

    storm::dd::Bdd& getPlayer2Strategy();

    bool hasInitialStatesRange() const;

    std::pair<ValueType, ValueType> const& getInitialStatesRange() const;

    boost::optional<std::pair<ValueType, ValueType>> initialStatesRange;
    storm::dd::Add<ValueType> values;
    boost::optional<storm::dd::Bdd> player1Strategy;
    boost::optional<storm::dd::Bdd> player2Strategy;
};

}  // namespace abstraction
}  // namespace storm::gbar
