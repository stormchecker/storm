#include "storm-gamebased-ar/abstraction/MenuGame.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"
#include "storm/exceptions/InvalidArgumentException.h"
#include "storm/exceptions/InvalidOperationException.h"
#include "storm/models/symbolic/StandardRewardModel.h"

namespace storm::gbar {
namespace abstraction {

template<typename ValueType>
MenuGame<ValueType>::MenuGame(std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates,
                              storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix, storm::dd::Bdd bottomStates,
                              std::set<storm::expressions::Variable> const& rowVariables, std::set<storm::expressions::Variable> const& columnVariables,
                              std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
                              std::set<storm::expressions::Variable> const& player1Variables, std::set<storm::expressions::Variable> const& player2Variables,
                              std::set<storm::expressions::Variable> const& allNondeterminismVariables,
                              std::set<storm::expressions::Variable> const& probabilisticBranchingVariables,
                              storm::expressions::ExpressionMap<storm::dd::Bdd> const& expressionToBddMap)
    : storm::models::symbolic::StochasticTwoPlayerGame<ValueType>(
          manager, reachableStates, initialStates, deadlockStates, transitionMatrix.sumAbstract(probabilisticBranchingVariables), rowVariables, nullptr,
          columnVariables, rowColumnMetaVariablePairs, player1Variables, player2Variables, allNondeterminismVariables),
      extendedTransitionMatrix(transitionMatrix),
      probabilisticBranchingVariables(probabilisticBranchingVariables),
      expressionToBddMap(expressionToBddMap),
      bottomStates(bottomStates) {
    // Intentionally left empty.
}

template<typename ValueType>
storm::dd::Bdd MenuGame<ValueType>::getStates(std::string const&) const {
    STORM_LOG_THROW(false, storm::exceptions::InvalidOperationException, "Menu games do not provide labels.");
}

template<typename ValueType>
storm::dd::Bdd MenuGame<ValueType>::getStates(storm::expressions::Expression const& expression) const {
    return this->getStates(expression, false);
}

template<typename ValueType>
storm::dd::Bdd MenuGame<ValueType>::getStates(storm::expressions::Expression const& expression, bool negated) const {
    if (expression.isTrue()) {
        return this->getReachableStates();
    } else if (expression.isFalse()) {
        return this->getManager().getBddZero();
    }

    auto it = expressionToBddMap.find(expression);
    STORM_LOG_THROW(it != expressionToBddMap.end(), storm::exceptions::InvalidArgumentException,
                    "The given expression was not used in the abstraction process and can therefore not be retrieved.");
    if (negated) {
        return !it->second && this->getReachableStates();
    } else {
        return it->second && this->getReachableStates();
    }
}

template<typename ValueType>
storm::dd::Bdd MenuGame<ValueType>::getBottomStates() const {
    return bottomStates;
}

template<typename ValueType>
storm::dd::Add<ValueType> const& MenuGame<ValueType>::getExtendedTransitionMatrix() const {
    return extendedTransitionMatrix;
}

template<typename ValueType>
std::set<storm::expressions::Variable> const& MenuGame<ValueType>::getProbabilisticBranchingVariables() const {
    return probabilisticBranchingVariables;
}

template<typename ValueType>
bool MenuGame<ValueType>::hasLabel(std::string const&) const {
    return false;
}

template class MenuGame<double>;
template class MenuGame<storm::RationalNumber>;

}  // namespace abstraction
}  // namespace storm::gbar
