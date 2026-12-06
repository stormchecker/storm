#include "storm-gamebased-ar/abstraction/SymbolicQuantitativeGameResult.h"
#include "storm/dd/sylvan/InternalSylvanBdd.h"

namespace storm::gbar {
namespace abstraction {

template<typename ValueType>
SymbolicQuantitativeGameResult<ValueType>::SymbolicQuantitativeGameResult(storm::dd::Add<ValueType> const& values) : values(values) {
    // Intentionally left empty.
}

template<typename ValueType>
SymbolicQuantitativeGameResult<ValueType>::SymbolicQuantitativeGameResult(boost::optional<std::pair<ValueType, ValueType>> const& initialStatesRange,
                                                                          storm::dd::Add<ValueType> const& values,
                                                                          boost::optional<storm::dd::Bdd> const& player1Strategy,
                                                                          boost::optional<storm::dd::Bdd> const& player2Strategy)
    : initialStatesRange(initialStatesRange), values(values), player1Strategy(player1Strategy), player2Strategy(player2Strategy) {
    // Intentionally left empty.
}

template<typename ValueType>
bool SymbolicQuantitativeGameResult<ValueType>::hasPlayer1Strategy() const {
    return static_cast<bool>(player1Strategy);
}

template<typename ValueType>
storm::dd::Bdd const& SymbolicQuantitativeGameResult<ValueType>::getPlayer1Strategy() const {
    return player1Strategy.get();
}

template<typename ValueType>
storm::dd::Bdd& SymbolicQuantitativeGameResult<ValueType>::getPlayer1Strategy() {
    return player1Strategy.get();
}

template<typename ValueType>
bool SymbolicQuantitativeGameResult<ValueType>::hasPlayer2Strategy() const {
    return static_cast<bool>(player2Strategy);
}

template<typename ValueType>
storm::dd::Bdd const& SymbolicQuantitativeGameResult<ValueType>::getPlayer2Strategy() const {
    return player2Strategy.get();
}

template<typename ValueType>
storm::dd::Bdd& SymbolicQuantitativeGameResult<ValueType>::getPlayer2Strategy() {
    return player2Strategy.get();
}

template<typename ValueType>
bool SymbolicQuantitativeGameResult<ValueType>::hasInitialStatesRange() const {
    return static_cast<bool>(initialStatesRange);
}

template<typename ValueType>
std::pair<ValueType, ValueType> const& SymbolicQuantitativeGameResult<ValueType>::getInitialStatesRange() const {
    return initialStatesRange.get();
}

template class SymbolicQuantitativeGameResult<double>;
template class SymbolicQuantitativeGameResult<storm::RationalNumber>;

}  // namespace abstraction
}  // namespace storm::gbar
