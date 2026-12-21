#include "storm/models/symbolic/Mdp.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"
#include "storm/models/symbolic/StandardRewardModel.h"

namespace storm {
namespace models {
namespace symbolic {

template<typename ValueType>
Mdp<ValueType>::Mdp(std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates, storm::dd::Bdd deadlockStates,
                    storm::dd::Add<ValueType> transitionMatrix, std::set<storm::expressions::Variable> const& rowVariables,
                    std::shared_ptr<storm::adapters::AddExpressionAdapter<ValueType>> rowExpressionAdapter,
                    std::set<storm::expressions::Variable> const& columnVariables,
                    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
                    std::set<storm::expressions::Variable> const& nondeterminismVariables,
                    std::map<std::string, storm::expressions::Expression> labelToExpressionMap,
                    std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : NondeterministicModel<ValueType>(storm::models::ModelType::Mdp, manager, reachableStates, initialStates, deadlockStates, transitionMatrix, rowVariables,
                                       rowExpressionAdapter, columnVariables, rowColumnMetaVariablePairs, nondeterminismVariables, labelToExpressionMap,
                                       rewardModels) {
    // Intentionally left empty.
}

template<typename ValueType>
Mdp<ValueType>::Mdp(std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates, storm::dd::Bdd deadlockStates,
                    storm::dd::Add<ValueType> transitionMatrix, std::set<storm::expressions::Variable> const& rowVariables,
                    std::set<storm::expressions::Variable> const& columnVariables,
                    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
                    std::set<storm::expressions::Variable> const& nondeterminismVariables, std::map<std::string, storm::dd::Bdd> labelToBddMap,
                    std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : NondeterministicModel<ValueType>(storm::models::ModelType::Mdp, manager, reachableStates, initialStates, deadlockStates, transitionMatrix, rowVariables,
                                       columnVariables, rowColumnMetaVariablePairs, nondeterminismVariables, labelToBddMap, rewardModels) {
    // Intentionally left empty.
}

template<typename ValueType>
template<typename NewValueType>
std::shared_ptr<Mdp<NewValueType>> Mdp<ValueType>::toValueType() const {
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

    return std::make_shared<Mdp<NewValueType>>(this->getManagerAsSharedPointer(), this->getReachableStates(), this->getInitialStates(),
                                               this->getDeadlockStates(), this->getTransitionMatrix().template toValueType<NewValueType>(),
                                               this->getRowVariables(), this->getColumnVariables(), this->getRowColumnMetaVariablePairs(),
                                               this->getNondeterminismVariables(), newLabelToBddMap, newRewardModels);
}

// Explicitly instantiate the template class.
template class Mdp<double>;
template class Mdp<storm::RationalNumber>;
template class Mdp<storm::RationalFunction>;

template std::shared_ptr<Mdp<double>> Mdp<storm::RationalNumber>::toValueType() const;

}  // namespace symbolic
}  // namespace models
}  // namespace storm
