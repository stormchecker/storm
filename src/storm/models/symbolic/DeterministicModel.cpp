#include "storm/models/symbolic/DeterministicModel.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"
#include "storm/models/symbolic/StandardRewardModel.h"

namespace storm {
namespace models {
namespace symbolic {

template<typename ValueType>
DeterministicModel<ValueType>::DeterministicModel(
    storm::models::ModelType const& modelType, std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates,
    storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix, std::set<storm::expressions::Variable> const& rowVariables,
    std::shared_ptr<storm::adapters::AddExpressionAdapter<ValueType>> rowExpressionAdapter, std::set<storm::expressions::Variable> const& columnVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
    std::map<std::string, storm::expressions::Expression> labelToExpressionMap, std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : Model<ValueType>(modelType, manager, reachableStates, initialStates, deadlockStates, transitionMatrix, rowVariables, rowExpressionAdapter,
                       columnVariables, rowColumnMetaVariablePairs, labelToExpressionMap, rewardModels) {
    // Intentionally left empty.
}

template<typename ValueType>
DeterministicModel<ValueType>::DeterministicModel(
    storm::models::ModelType const& modelType, std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates,
    storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix, std::set<storm::expressions::Variable> const& rowVariables,
    std::set<storm::expressions::Variable> const& columnVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
    std::map<std::string, storm::dd::Bdd> labelToBddMap, std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : Model<ValueType>(modelType, manager, reachableStates, initialStates, deadlockStates, transitionMatrix, rowVariables, columnVariables,
                       rowColumnMetaVariablePairs, labelToBddMap, rewardModels) {
    // Intentionally left empty.
}

// Explicitly instantiate the template class.
template class DeterministicModel<double>;
template class DeterministicModel<storm::RationalNumber>;
template class DeterministicModel<storm::RationalFunction>;

}  // namespace symbolic
}  // namespace models
}  // namespace storm
