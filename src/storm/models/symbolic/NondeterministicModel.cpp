#include "storm/models/symbolic/NondeterministicModel.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"
#include "storm/models/symbolic/StandardRewardModel.h"

namespace storm {
namespace models {
namespace symbolic {

template<typename ValueType>
NondeterministicModel<ValueType>::NondeterministicModel(
    storm::models::ModelType const& modelType, std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates,
    storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix, std::set<storm::expressions::Variable> const& rowVariables,
    std::shared_ptr<storm::adapters::AddExpressionAdapter<ValueType>> rowExpressionAdapter, std::set<storm::expressions::Variable> const& columnVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
    std::set<storm::expressions::Variable> const& nondeterminismVariables, std::map<std::string, storm::expressions::Expression> labelToExpressionMap,
    std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : Model<ValueType>(modelType, manager, reachableStates, initialStates, deadlockStates, transitionMatrix, rowVariables, rowExpressionAdapter,
                       columnVariables, rowColumnMetaVariablePairs, labelToExpressionMap, rewardModels),
      nondeterminismVariables(nondeterminismVariables) {
    createIllegalMask();
}

template<typename ValueType>
NondeterministicModel<ValueType>::NondeterministicModel(
    storm::models::ModelType const& modelType, std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates,
    storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix, std::set<storm::expressions::Variable> const& rowVariables,
    std::set<storm::expressions::Variable> const& columnVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
    std::set<storm::expressions::Variable> const& nondeterminismVariables, std::map<std::string, storm::dd::Bdd> labelToBddMap,
    std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : Model<ValueType>(modelType, manager, reachableStates, initialStates, deadlockStates, transitionMatrix, rowVariables, columnVariables,
                       rowColumnMetaVariablePairs, labelToBddMap, rewardModels),
      nondeterminismVariables(nondeterminismVariables) {
    createIllegalMask();
}

template<typename ValueType>
uint_fast64_t NondeterministicModel<ValueType>::getNumberOfChoices() const {
    std::set<storm::expressions::Variable> rowAndNondeterminismVariables;
    std::set_union(this->getNondeterminismVariables().begin(), this->getNondeterminismVariables().end(), this->getRowVariables().begin(),
                   this->getRowVariables().end(), std::inserter(rowAndNondeterminismVariables, rowAndNondeterminismVariables.begin()));

    storm::dd::Add<uint_fast64_t> tmp = this->getTransitionMatrix()
                                            .notZero()
                                            .existsAbstract(this->getColumnVariables())
                                            .template toAdd<uint_fast64_t>()
                                            .sumAbstract(rowAndNondeterminismVariables);
    return tmp.getValue();
}

template<typename ValueType>
std::set<storm::expressions::Variable> const& NondeterministicModel<ValueType>::getNondeterminismVariables() const {
    return nondeterminismVariables;
}

template<typename ValueType>
storm::dd::Bdd const& NondeterministicModel<ValueType>::getIllegalMask() const {
    return illegalMask;
}

template<typename ValueType>
storm::dd::Bdd NondeterministicModel<ValueType>::getIllegalSuccessorMask() const {
    storm::dd::Bdd transitionMatrixBdd = this->getTransitionMatrix().notZero();
    return !transitionMatrixBdd && transitionMatrixBdd.existsAbstract(this->getColumnVariables());
}

template<typename ValueType>
void NondeterministicModel<ValueType>::printModelInformationToStream(std::ostream& out) const {
    this->printModelInformationHeaderToStream(out);
    out << "Choices: \t" << this->getNumberOfChoices() << '\n';
    this->printModelInformationFooterToStream(out);
}

template<typename ValueType>
void NondeterministicModel<ValueType>::printDdVariableInformationToStream(std::ostream& out) const {
    uint_fast64_t nondeterminismVariableCount = 0;
    for (auto const& metaVariable : this->getNondeterminismVariables()) {
        nondeterminismVariableCount += this->getManager().getMetaVariable(metaVariable).getNumberOfDdVariables();
    }
    Model<ValueType>::printDdVariableInformationToStream(out);
    out << ", nondeterminism: " << this->getNondeterminismVariables().size() << " meta variables (" << nondeterminismVariableCount << " DD variables)";
}

template<typename ValueType>
void NondeterministicModel<ValueType>::reduceToStateBasedRewards() {
    for (auto& rewardModel : this->getRewardModels()) {
        rewardModel.second.reduceToStateBasedRewards(this->getTransitionMatrix(), this->getRowVariables(), this->getColumnVariables(), false);
    }
}

template<typename ValueType>
void NondeterministicModel<ValueType>::createIllegalMask() {
    // Prepare the mask of illegal nondeterministic choices.
    illegalMask = !(this->getTransitionMatrix().notZero().existsAbstract(this->getColumnVariables())) && this->getReachableStates();
}

template<typename ValueType>
storm::dd::Bdd NondeterministicModel<ValueType>::getQualitativeTransitionMatrix(bool keepNondeterminism) const {
    if (!keepNondeterminism) {
        return this->getTransitionMatrix().notZero().existsAbstract(this->getNondeterminismVariables());
    } else {
        return Model<ValueType>::getQualitativeTransitionMatrix(keepNondeterminism);
    }
}

// Explicitly instantiate the template class.
template class NondeterministicModel<double>;
template class NondeterministicModel<storm::RationalNumber>;
template class NondeterministicModel<storm::RationalFunction>;

}  // namespace symbolic
}  // namespace models
}  // namespace storm
