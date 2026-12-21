#include "storm/models/symbolic/MarkovAutomaton.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"
#include "storm/models/symbolic/StandardRewardModel.h"

namespace storm {
namespace models {
namespace symbolic {

template<typename ValueType>
MarkovAutomaton<ValueType>::MarkovAutomaton(
    std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd markovianMarker, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates,
    storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix, std::set<storm::expressions::Variable> const& rowVariables,
    std::shared_ptr<storm::adapters::AddExpressionAdapter<ValueType>> rowExpressionAdapter, std::set<storm::expressions::Variable> const& columnVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
    std::set<storm::expressions::Variable> const& nondeterminismVariables, std::map<std::string, storm::expressions::Expression> labelToExpressionMap,
    std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : NondeterministicModel<ValueType>(storm::models::ModelType::MarkovAutomaton, manager, reachableStates, initialStates, deadlockStates, transitionMatrix,
                                       rowVariables, rowExpressionAdapter, columnVariables, rowColumnMetaVariablePairs, nondeterminismVariables,
                                       labelToExpressionMap, rewardModels),
      markovianMarker(markovianMarker) {
    // Compute all Markovian info.
    computeMarkovianChoicesAndStates();
    convertToExitRatesAndProbabilities();
}

template<typename ValueType>
MarkovAutomaton<ValueType>::MarkovAutomaton(
    std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd markovianMarker, storm::dd::Bdd reachableStates, storm::dd::Bdd initialStates,
    storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix, std::set<storm::expressions::Variable> const& rowVariables,
    std::set<storm::expressions::Variable> const& columnVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
    std::set<storm::expressions::Variable> const& nondeterminismVariables, std::map<std::string, storm::dd::Bdd> labelToBddMap,
    std::unordered_map<std::string, RewardModelType> const& rewardModels, std::optional<storm::dd::Add<ValueType>> exitRateVector)
    : NondeterministicModel<ValueType>(storm::models::ModelType::MarkovAutomaton, manager, reachableStates, initialStates, deadlockStates, transitionMatrix,
                                       rowVariables, columnVariables, rowColumnMetaVariablePairs, nondeterminismVariables, labelToBddMap, rewardModels),
      markovianMarker(markovianMarker) {
    computeMarkovianChoicesAndStates();
    if (exitRateVector) {
        // The given transition matrix is already correctly normalized and the exit rates are already known.
        this->exitRateVector = std::move(exitRateVector).value();
    } else {
        // Derive the exit rates from the (not yet normalized) transition matrix.
        convertToExitRatesAndProbabilities();
    }
}

template<typename ValueType>
void MarkovAutomaton<ValueType>::computeMarkovianChoicesAndStates() {
    // Compute the Markovian choices.
    this->markovianChoices = this->getQualitativeTransitionMatrix() && this->markovianMarker;

    // Compute the probabilistic states.
    std::set<storm::expressions::Variable> columnAndNondeterminsmVariables;
    std::set_union(this->getColumnVariables().begin(), this->getColumnVariables().end(), this->getNondeterminismVariables().begin(),
                   this->getNondeterminismVariables().end(), std::inserter(columnAndNondeterminsmVariables, columnAndNondeterminsmVariables.begin()));
    this->probabilisticStates = (this->getQualitativeTransitionMatrix() && !markovianMarker).existsAbstract(columnAndNondeterminsmVariables);

    // Compute the Markovian states.
    this->markovianStates = markovianChoices.existsAbstract(columnAndNondeterminsmVariables);
}

template<typename ValueType>
void MarkovAutomaton<ValueType>::convertToExitRatesAndProbabilities() {
    std::set<storm::expressions::Variable> columnAndNondeterminsmVariables;
    std::set_union(this->getColumnVariables().begin(), this->getColumnVariables().end(), this->getNondeterminismVariables().begin(),
                   this->getNondeterminismVariables().end(), std::inserter(columnAndNondeterminsmVariables, columnAndNondeterminsmVariables.begin()));

    // Compute the vector of exit rates.
    this->exitRateVector = (this->getTransitionMatrix() * this->markovianMarker.template toAdd<ValueType>()).sumAbstract(columnAndNondeterminsmVariables);

    // Modify the transition matrix so all choices are probabilistic and the Markovian choices additionally
    // have a rate.
    this->transitionMatrix = this->transitionMatrix / this->markovianChoices.ite(this->exitRateVector, this->getManager().template getAddOne<ValueType>());
}

template<typename ValueType>
storm::dd::Bdd const& MarkovAutomaton<ValueType>::getMarkovianMarker() const {
    return this->markovianMarker;
}

template<typename ValueType>
storm::dd::Bdd const& MarkovAutomaton<ValueType>::getMarkovianStates() const {
    return this->markovianStates;
}

template<typename ValueType>
storm::dd::Bdd const& MarkovAutomaton<ValueType>::getMarkovianChoices() const {
    return this->markovianChoices;
}

template<typename ValueType>
storm::dd::Bdd const& MarkovAutomaton<ValueType>::getProbabilisticStates() const {
    return this->markovianStates;
}

template<typename ValueType>
bool MarkovAutomaton<ValueType>::hasHybridStates() const {
    return !(this->probabilisticStates && this->markovianStates).isZero();
}

template<typename ValueType>
bool MarkovAutomaton<ValueType>::isClosed() {
    return !this->hasHybridStates();
}

template<typename ValueType>
MarkovAutomaton<ValueType> MarkovAutomaton<ValueType>::close() {
    // Create the new transition matrix by deleting all Markovian transitions from probabilistic states.
    storm::dd::Add<ValueType> newTransitionMatrix = this->probabilisticStates.ite(
        this->getTransitionMatrix() * (!this->getMarkovianMarker()).template toAdd<ValueType>(), this->getTransitionMatrix() * this->getExitRateVector());

    return MarkovAutomaton<ValueType>(this->getManagerAsSharedPointer(), this->getMarkovianMarker(), this->getReachableStates(), this->getInitialStates(),
                                      this->getDeadlockStates(), newTransitionMatrix, this->getRowVariables(), this->getRowExpressionAdapter(),
                                      this->getColumnVariables(), this->getRowColumnMetaVariablePairs(), this->getNondeterminismVariables(),
                                      this->getLabelToExpressionMap(), this->getRewardModels());
}

template<typename ValueType>
storm::dd::Add<ValueType> const& MarkovAutomaton<ValueType>::getExitRateVector() const {
    return this->exitRateVector;
}

template<typename ValueType>
template<typename NewValueType>
std::shared_ptr<MarkovAutomaton<NewValueType>> MarkovAutomaton<ValueType>::toValueType() const {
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

    return std::make_shared<MarkovAutomaton<NewValueType>>(
        this->getManagerAsSharedPointer(), this->getMarkovianMarker(), this->getReachableStates(), this->getInitialStates(), this->getDeadlockStates(),
        this->getTransitionMatrix().template toValueType<NewValueType>(), this->getRowVariables(), this->getColumnVariables(),
        this->getRowColumnMetaVariablePairs(), this->getNondeterminismVariables(), newLabelToBddMap, newRewardModels,
        this->exitRateVector.template toValueType<NewValueType>());
}

// Explicitly instantiate the template class.
template class MarkovAutomaton<double>;
template class MarkovAutomaton<storm::RationalNumber>;
template class MarkovAutomaton<storm::RationalFunction>;

template std::shared_ptr<MarkovAutomaton<double>> MarkovAutomaton<storm::RationalNumber>::toValueType() const;

}  // namespace symbolic
}  // namespace models
}  // namespace storm
