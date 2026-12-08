#include "storm/models/symbolic/StochasticTwoPlayerGame.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"
#include "storm/models/symbolic/StandardRewardModel.h"

namespace storm {
namespace models {
namespace symbolic {

template<typename ValueType>
StochasticTwoPlayerGame<ValueType>::StochasticTwoPlayerGame(
    std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates, storm::dd::Bdd deadlockStates,
    storm::dd::Add<ValueType> transitionMatrix, std::set<storm::expressions::Variable> const& rowVariables,
    std::shared_ptr<storm::adapters::AddExpressionAdapter<ValueType>> rowExpressionAdapter, std::set<storm::expressions::Variable> const& columnVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
    std::set<storm::expressions::Variable> const& player1Variables, std::set<storm::expressions::Variable> const& player2Variables,
    std::set<storm::expressions::Variable> const& nondeterminismVariables, std::map<std::string, storm::expressions::Expression> labelToExpressionMap,
    std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : NondeterministicModel<ValueType>(storm::models::ModelType::S2pg, manager, reachableStates, initialStates, deadlockStates, transitionMatrix, rowVariables,
                                       rowExpressionAdapter, columnVariables, rowColumnMetaVariablePairs, nondeterminismVariables, labelToExpressionMap,
                                       rewardModels),
      player1Variables(player1Variables),
      player2Variables(player2Variables) {
    createIllegalMasks();
}

template<typename ValueType>
StochasticTwoPlayerGame<ValueType>::StochasticTwoPlayerGame(
    std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates, storm::dd::Bdd deadlockStates,
    storm::dd::Add<ValueType> transitionMatrix, std::set<storm::expressions::Variable> const& rowVariables,
    std::set<storm::expressions::Variable> const& columnVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
    std::set<storm::expressions::Variable> const& player1Variables, std::set<storm::expressions::Variable> const& player2Variables,
    std::set<storm::expressions::Variable> const& nondeterminismVariables, std::map<std::string, storm::dd::Bdd> labelToBddMap,
    std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : NondeterministicModel<ValueType>(storm::models::ModelType::S2pg, manager, reachableStates, initialStates, deadlockStates, transitionMatrix, rowVariables,
                                       columnVariables, rowColumnMetaVariablePairs, nondeterminismVariables, labelToBddMap, rewardModels),
      player1Variables(player1Variables),
      player2Variables(player2Variables) {
    createIllegalMasks();
}

template<typename ValueType>
void StochasticTwoPlayerGame<ValueType>::createIllegalMasks() {
    // Compute legal player 1 mask.
    this->illegalPlayer1Mask = this->getTransitionMatrix().notZero().existsAbstract(this->getColumnVariables()).existsAbstract(this->getPlayer2Variables());

    // Correct the mask for player 2. This is necessary, because it is not yet restricted to the legal choices of player 1.
    illegalPlayer2Mask = this->getIllegalMask() && this->illegalPlayer1Mask;

    // Then set the illegal mask for player 1 correctly.
    this->illegalPlayer1Mask = !illegalPlayer1Mask && this->getReachableStates();
}

template<typename ValueType>
storm::dd::Bdd StochasticTwoPlayerGame<ValueType>::getIllegalPlayer1Mask() const {
    return illegalPlayer1Mask;
}

template<typename ValueType>
storm::dd::Bdd StochasticTwoPlayerGame<ValueType>::getIllegalPlayer2Mask() const {
    return illegalPlayer2Mask;
}

template<typename ValueType>
std::set<storm::expressions::Variable> const& StochasticTwoPlayerGame<ValueType>::getPlayer1Variables() const {
    return player1Variables;
}

template<typename ValueType>
std::set<storm::expressions::Variable> const& StochasticTwoPlayerGame<ValueType>::getPlayer2Variables() const {
    return player2Variables;
}

template<typename ValueType>
template<typename NewValueType>
std::shared_ptr<StochasticTwoPlayerGame<NewValueType>> StochasticTwoPlayerGame<ValueType>::toValueType() const {
    typedef typename NondeterministicModel<NewValueType>::RewardModelType NewRewardModelType;
    std::unordered_map<std::string, NewRewardModelType> newRewardModels;

    for (auto const& e : this->getRewardModels()) {
        newRewardModels.emplace(e.first, e.second.template toValueType<NewValueType>());
    }

    auto newLabelToBddMap = this->getLabelToBddMap();
    newLabelToBddMap.erase("init");
    newLabelToBddMap.erase("deadlock");
    // Convert expression-based labels to BDD-based ones.
    for (auto const& labelExpressionPair : this->getLabelToExpressionMap()) {
        newLabelToBddMap.emplace(labelExpressionPair.first, this->getStates(labelExpressionPair.first));
    }

    return std::make_shared<StochasticTwoPlayerGame<NewValueType>>(this->getManagerAsSharedPointer(), this->getReachableStates(), this->getInitialStates(),
                                                                   this->getDeadlockStates(), this->getTransitionMatrix().template toValueType<NewValueType>(),
                                                                   this->getRowVariables(), this->getColumnVariables(), this->getRowColumnMetaVariablePairs(),
                                                                   this->getPlayer1Variables(), this->getPlayer2Variables(), this->getNondeterminismVariables(),
                                                                   newLabelToBddMap, newRewardModels);
}

template<typename ValueType>
uint64_t StochasticTwoPlayerGame<ValueType>::getNumberOfPlayer2States() const {
    return this->getQualitativeTransitionMatrix().existsAbstract(this->getColumnVariables()).getNonZeroCount();
}

// Explicitly instantiate the template class.
template class StochasticTwoPlayerGame<double>;
template class StochasticTwoPlayerGame<storm::RationalNumber>;
template class StochasticTwoPlayerGame<storm::RationalFunction>;

template std::shared_ptr<StochasticTwoPlayerGame<double>> StochasticTwoPlayerGame<storm::RationalNumber>::toValueType<double>() const;

}  // namespace symbolic
}  // namespace models
}  // namespace storm
