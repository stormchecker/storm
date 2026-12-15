#include "storm/models/symbolic/Ctmc.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"
#include "storm/models/symbolic/StandardRewardModel.h"

namespace storm {
namespace models {
namespace symbolic {

template<typename ValueType>
Ctmc<ValueType>::Ctmc(std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates,
                      storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix, std::set<storm::expressions::Variable> const& rowVariables,
                      std::shared_ptr<storm::adapters::AddExpressionAdapter<ValueType>> rowExpressionAdapter,
                      std::set<storm::expressions::Variable> const& columnVariables,
                      std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
                      std::map<std::string, storm::expressions::Expression> labelToExpressionMap,
                      std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : DeterministicModel<ValueType>(storm::models::ModelType::Ctmc, manager, reachableStates, initialStates, deadlockStates, transitionMatrix, rowVariables,
                                    rowExpressionAdapter, columnVariables, rowColumnMetaVariablePairs, labelToExpressionMap, rewardModels) {
    // Intentionally left empty.
}

template<typename ValueType>
Ctmc<ValueType>::Ctmc(std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates,
                      storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix, boost::optional<storm::dd::Add<ValueType>> exitRateVector,
                      std::set<storm::expressions::Variable> const& rowVariables,
                      std::shared_ptr<storm::adapters::AddExpressionAdapter<ValueType>> rowExpressionAdapter,
                      std::set<storm::expressions::Variable> const& columnVariables,
                      std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
                      std::map<std::string, storm::expressions::Expression> labelToExpressionMap,
                      std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : DeterministicModel<ValueType>(storm::models::ModelType::Ctmc, manager, reachableStates, initialStates, deadlockStates, transitionMatrix, rowVariables,
                                    rowExpressionAdapter, columnVariables, rowColumnMetaVariablePairs, labelToExpressionMap, rewardModels),
      exitRates(exitRateVector) {
    // Intentionally left empty.
}

template<typename ValueType>
Ctmc<ValueType>::Ctmc(std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates,
                      storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix, std::set<storm::expressions::Variable> const& rowVariables,
                      std::set<storm::expressions::Variable> const& columnVariables,
                      std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
                      std::map<std::string, storm::dd::Bdd> labelToBddMap, std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : DeterministicModel<ValueType>(storm::models::ModelType::Ctmc, manager, reachableStates, initialStates, deadlockStates, transitionMatrix, rowVariables,
                                    columnVariables, rowColumnMetaVariablePairs, labelToBddMap, rewardModels) {
    // Intentionally left empty.
}

template<typename ValueType>
Ctmc<ValueType>::Ctmc(std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates,
                      storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix, boost::optional<storm::dd::Add<ValueType>> exitRateVector,
                      std::set<storm::expressions::Variable> const& rowVariables, std::set<storm::expressions::Variable> const& columnVariables,
                      std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
                      std::map<std::string, storm::dd::Bdd> labelToBddMap, std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : DeterministicModel<ValueType>(storm::models::ModelType::Ctmc, manager, reachableStates, initialStates, deadlockStates, transitionMatrix, rowVariables,
                                    columnVariables, rowColumnMetaVariablePairs, labelToBddMap, rewardModels),
      exitRates(exitRateVector) {
    // Intentionally left empty.
}

template<typename ValueType>
storm::dd::Add<ValueType> const& Ctmc<ValueType>::getExitRateVector() const {
    if (!exitRates) {
        exitRates = this->getTransitionMatrix().sumAbstract(this->getColumnVariables());
    }
    return exitRates.get();
}

template<typename ValueType>
void Ctmc<ValueType>::reduceToStateBasedRewards() {
    for (auto& rewardModel : this->getRewardModels()) {
        if (rewardModel.second.hasStateActionRewards()) {
            rewardModel.second.getStateActionRewardVector() *= getExitRateVector();
        }
        rewardModel.second.reduceToStateBasedRewards(this->getTransitionMatrix(), this->getRowVariables(), this->getColumnVariables(), true);
    }
}

template<typename ValueType>
storm::dd::Add<ValueType> Ctmc<ValueType>::computeProbabilityMatrix() const {
    return this->getTransitionMatrix() / this->getExitRateVector();
}

template<typename ValueType>
template<typename NewValueType>
std::shared_ptr<Ctmc<NewValueType>> Ctmc<ValueType>::toValueType() const {
    typedef typename DeterministicModel<NewValueType>::RewardModelType NewRewardModelType;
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

    return std::make_shared<Ctmc<NewValueType>>(this->getManagerAsSharedPointer(), this->getReachableStates(), this->getInitialStates(),
                                                this->getDeadlockStates(), this->getTransitionMatrix().template toValueType<NewValueType>(),
                                                this->getExitRateVector().template toValueType<NewValueType>(), this->getRowVariables(),
                                                this->getColumnVariables(), this->getRowColumnMetaVariablePairs(), newLabelToBddMap, newRewardModels);
}

// Explicitly instantiate the template class.
template class Ctmc<double>;
template class Ctmc<storm::RationalNumber>;
template class Ctmc<storm::RationalFunction>;

template std::shared_ptr<Ctmc<double>> Ctmc<storm::RationalNumber>::toValueType() const;

}  // namespace symbolic
}  // namespace models
}  // namespace storm
