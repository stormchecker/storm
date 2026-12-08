#include "storm-gamebased-ar/abstraction/AbstractionInformation.h"

#include "storm/dd/DdManager.h"
#include "storm/environment/Environment.h"
#include "storm/storage/BitVector.h"

#include "storm/exceptions/InvalidOperationException.h"
#include "storm/utility/macros.h"

#include "storm/expressions/Expression.h"
#include "storm/expressions/ExpressionManager.h"

namespace storm::gbar {
namespace abstraction {

AbstractionInformation::AbstractionInformation(storm::Environment const& env, storm::expressions::ExpressionManager& expressionManager,
                                               std::set<storm::expressions::Variable> const& abstractedVariables,
                                               std::unique_ptr<storm::solver::SmtSolver>&& smtSolver, AbstractionInformationOptions const& options)
    : expressionManager(expressionManager),
      equivalenceChecker(std::move(smtSolver)),
      abstractedVariables(abstractedVariables),
      constraints(options.constraints),
      ddManager(storm::dd::DdManager::create(options.ddType, env)),
      allPredicateIdentities(ddManager->getBddOne()),
      allLocationIdentities(ddManager->getBddOne()),
      expressionToBddMap() {
    // Intentionally left empty.
}

void AbstractionInformation::addExpressionVariable(storm::expressions::Variable const& variable) {
    abstractedVariables.insert(variable);
}

void AbstractionInformation::addExpressionVariable(storm::expressions::Variable const& variable, storm::expressions::Expression const& constraint) {
    addExpressionVariable(variable);
    addConstraint(constraint);
}

void AbstractionInformation::addConstraint(storm::expressions::Expression const& constraint) {
    constraints.push_back(constraint);
}

uint_fast64_t AbstractionInformation::getOrAddPredicate(storm::expressions::Expression const& predicate) {
    // Check if we already have an equivalent predicate.
    for (uint64_t index = 0; index < predicates.size(); ++index) {
        auto const& oldPredicate = predicates[index];
        if (equivalenceChecker.areEquivalent(oldPredicate, predicate)) {
            expressionToBddMap[predicate] = expressionToBddMap.at(oldPredicate);
            return index;
        }
    }

    std::size_t predicateIndex = predicates.size();
    predicateToIndexMap[predicate] = predicateIndex;

    // Add the new predicate to the list of known predicates.
    predicates.push_back(predicate);

    // Add DD variables for the new predicate.
    std::stringstream stream;
    stream << predicate;
    std::pair<storm::expressions::Variable, storm::expressions::Variable> newMetaVariable = ddManager->addMetaVariable(stream.str());

    predicateDdVariables.push_back(newMetaVariable);
    extendedPredicateDdVariables.push_back(newMetaVariable);
    predicateBdds.emplace_back(ddManager->getEncoding(newMetaVariable.first, 1), ddManager->getEncoding(newMetaVariable.second, 1));
    predicateIdentities.push_back(ddManager->getEncoding(newMetaVariable.first, 1).iff(ddManager->getEncoding(newMetaVariable.second, 1)));
    allPredicateIdentities &= predicateIdentities.back();
    sourceVariables.insert(newMetaVariable.first);
    successorVariables.insert(newMetaVariable.second);
    sourcePredicateVariables.insert(newMetaVariable.first);
    successorPredicateVariables.insert(newMetaVariable.second);
    orderedSourcePredicateVariables.push_back(newMetaVariable.first);
    orderedSuccessorPredicateVariables.push_back(newMetaVariable.second);
    ddVariableIndexToPredicateIndexMap[predicateIdentities.back().getIndex()] = predicateIndex;
    expressionToBddMap[predicate] = predicateBdds[predicateIndex].first && !bottomStateBdds.first;

    return predicateIndex;
}

std::vector<uint_fast64_t> AbstractionInformation::addPredicates(std::vector<storm::expressions::Expression> const& predicates) {
    std::vector<uint_fast64_t> predicateIndices;
    for (auto const& predicate : predicates) {
        predicateIndices.push_back(this->getOrAddPredicate(predicate));
    }
    return predicateIndices;
}

std::vector<storm::expressions::Expression> const& AbstractionInformation::getConstraints() const {
    return constraints;
}

storm::expressions::ExpressionManager& AbstractionInformation::getExpressionManager() {
    return expressionManager.get();
}

storm::expressions::ExpressionManager const& AbstractionInformation::getExpressionManager() const {
    return expressionManager.get();
}

storm::dd::DdManager& AbstractionInformation::getDdManager() {
    return *ddManager;
}

storm::dd::DdManager const& AbstractionInformation::getDdManager() const {
    return *ddManager;
}

std::shared_ptr<storm::dd::DdManager> AbstractionInformation::getDdManagerAsSharedPointer() {
    return ddManager;
}

std::shared_ptr<storm::dd::DdManager const> AbstractionInformation::getDdManagerAsSharedPointer() const {
    return ddManager;
}

std::vector<storm::expressions::Expression> const& AbstractionInformation::getPredicates() const {
    return predicates;
}

std::vector<storm::expressions::Expression> AbstractionInformation::getPredicates(storm::storage::BitVector const& predicateValuation) const {
    STORM_LOG_ASSERT(predicateValuation.size() == this->getNumberOfPredicates(), "Size of predicate valuation does not match number of predicates.");

    std::vector<storm::expressions::Expression> result;
    for (uint64_t index = 0; index < this->getNumberOfPredicates(); ++index) {
        if (predicateValuation[index]) {
            result.push_back(this->getPredicateByIndex(index));
        } else {
            result.push_back(!this->getPredicateByIndex(index));
        }
    }

    return result;
}

std::vector<storm::expressions::Expression> AbstractionInformation::getPredicatesExcludingBottom(storm::storage::BitVector const& predicateValuation) const {
    uint64_t offset = 1 + this->getNumberOfDdSourceLocationVariables();
    STORM_LOG_ASSERT(predicateValuation.size() == this->getNumberOfPredicates() + offset, "Size of predicate valuation does not match number of predicates.");

    std::vector<storm::expressions::Expression> result;
    for (uint64_t index = 0; index < this->getNumberOfPredicates(); ++index) {
        if (predicateValuation[index + offset]) {
            result.push_back(this->getPredicateByIndex(index));
        } else {
            result.push_back(!this->getPredicateByIndex(index));
        }
    }

    return result;
}

storm::expressions::Expression const& AbstractionInformation::getPredicateByIndex(uint_fast64_t index) const {
    return predicates[index];
}

storm::dd::Bdd AbstractionInformation::getPredicateSourceVariable(storm::expressions::Expression const& predicate) const {
    auto indexIt = predicateToIndexMap.find(predicate);
    STORM_LOG_THROW(indexIt != predicateToIndexMap.end(), storm::exceptions::InvalidOperationException, "Cannot retrieve BDD for unknown predicate.");
    return predicateBdds[indexIt->second].first;
}

bool AbstractionInformation::hasPredicate(storm::expressions::Expression const& predicate) const {
    return predicateToIndexMap.find(predicate) != predicateToIndexMap.end();
}

std::size_t AbstractionInformation::getNumberOfPredicates() const {
    return predicates.size();
}

std::set<storm::expressions::Variable> const& AbstractionInformation::getAbstractedVariables() const {
    return abstractedVariables;
}

void AbstractionInformation::createEncodingVariables(uint64_t player1VariableCount, uint64_t player2VariableCount, uint64_t auxVariableCount) {
    STORM_LOG_THROW(player1Variables.empty() && player2Variables.empty() && auxVariables.empty(), storm::exceptions::InvalidOperationException,
                    "Variables have already been created.");

    for (uint64_t index = 0; index < player1VariableCount; ++index) {
        storm::expressions::Variable newVariable = ddManager->addMetaVariable("pl1." + std::to_string(index)).first;
        player1Variables.push_back(newVariable);
        player1VariableBdds.push_back(ddManager->getEncoding(newVariable, 1));
    }
    STORM_LOG_DEBUG("Created " << player1VariableCount << " player 1 variables.");

    for (uint64_t index = 0; index < player2VariableCount; ++index) {
        storm::expressions::Variable newVariable = ddManager->addMetaVariable("pl2." + std::to_string(index)).first;
        player2Variables.push_back(newVariable);
        player2VariableBdds.push_back(ddManager->getEncoding(newVariable, 1));
    }
    STORM_LOG_DEBUG("Created " << player2VariableCount << " player 2 variables.");

    for (uint64_t index = 0; index < auxVariableCount; ++index) {
        storm::expressions::Variable newVariable = ddManager->addMetaVariable("aux_" + std::to_string(index)).first;
        auxVariables.push_back(newVariable);
        auxVariableBdds.push_back(ddManager->getEncoding(newVariable, 1));
    }
    STORM_LOG_DEBUG("Created " << auxVariableCount << " auxiliary variables.");

    bottomStateVariables = ddManager->addMetaVariable("bot");
    bottomStateBdds = std::make_pair(ddManager->getEncoding(bottomStateVariables.first, 1), ddManager->getEncoding(bottomStateVariables.second, 1));
    extendedPredicateDdVariables.push_back(bottomStateVariables);
}

storm::dd::Bdd AbstractionInformation::encodePlayer1Choice(uint_fast64_t index, uint_fast64_t end) const {
    return encodeChoice(index, 0, end, player1VariableBdds);
}

uint_fast64_t AbstractionInformation::decodePlayer1Choice(storm::expressions::Valuation const& valuation, uint_fast64_t end) const {
    return decodeChoice(valuation, 0, end, player1Variables);
}

storm::dd::Bdd AbstractionInformation::encodePlayer2Choice(uint_fast64_t index, uint_fast64_t start, uint_fast64_t end) const {
    return encodeChoice(index, start, end, player2VariableBdds);
}

uint_fast64_t AbstractionInformation::decodePlayer2Choice(storm::expressions::Valuation const& valuation, uint_fast64_t end) const {
    return decodeChoice(valuation, 0, end, player2Variables);
}

storm::dd::Bdd AbstractionInformation::encodeAux(uint_fast64_t index, uint_fast64_t start, uint_fast64_t end) const {
    return encodeChoice(index, start, end, auxVariableBdds);
}

uint_fast64_t AbstractionInformation::decodeAux(storm::expressions::Valuation const& valuation, uint_fast64_t start, uint_fast64_t end) const {
    return decodeChoice(valuation, start, end, auxVariables);
}

std::vector<storm::expressions::Variable> const& AbstractionInformation::getPlayer1Variables() const {
    return player1Variables;
}

std::set<storm::expressions::Variable> AbstractionInformation::getPlayer1VariableSet(uint_fast64_t count) const {
    return std::set<storm::expressions::Variable>(player1Variables.begin(), player1Variables.begin() + count);
}

std::vector<storm::expressions::Variable> const& AbstractionInformation::getPlayer2Variables() const {
    return player2Variables;
}

std::set<storm::expressions::Variable> AbstractionInformation::getPlayer2VariableSet(uint_fast64_t count) const {
    return std::set<storm::expressions::Variable>(player2Variables.begin(), player2Variables.begin() + count);
}

std::vector<storm::expressions::Variable> const& AbstractionInformation::getAuxVariables() const {
    return auxVariables;
}

storm::expressions::Variable const& AbstractionInformation::getAuxVariable(uint_fast64_t index) const {
    return auxVariables[index];
}

std::set<storm::expressions::Variable> AbstractionInformation::getAuxVariableSet(uint_fast64_t start, uint_fast64_t end) const {
    return std::set<storm::expressions::Variable>(auxVariables.begin() + start, auxVariables.begin() + end);
}

std::set<storm::expressions::Variable> const& AbstractionInformation::getSourceVariables() const {
    return sourceVariables;
}

std::set<storm::expressions::Variable> const& AbstractionInformation::getSuccessorVariables() const {
    return successorVariables;
}

std::set<storm::expressions::Variable> const& AbstractionInformation::getSourcePredicateVariables() const {
    return sourcePredicateVariables;
}

std::set<storm::expressions::Variable> const& AbstractionInformation::getSuccessorPredicateVariables() const {
    return successorPredicateVariables;
}

std::vector<storm::expressions::Variable> const& AbstractionInformation::getOrderedSourcePredicateVariables() const {
    return orderedSourcePredicateVariables;
}

std::vector<storm::expressions::Variable> const& AbstractionInformation::getOrderedSuccessorPredicateVariables() const {
    return orderedSuccessorPredicateVariables;
}

storm::dd::Bdd const& AbstractionInformation::getAllPredicateIdentities() const {
    return allPredicateIdentities;
}
storm::dd::Bdd const& AbstractionInformation::getAllLocationIdentities() const {
    return allLocationIdentities;
}

std::size_t AbstractionInformation::getPlayer1VariableCount() const {
    return player1Variables.size();
}

std::size_t AbstractionInformation::getPlayer2VariableCount() const {
    return player2Variables.size();
}

std::size_t AbstractionInformation::getAuxVariableCount() const {
    return auxVariables.size();
}

storm::expressions::ExpressionMap<storm::dd::Bdd> const& AbstractionInformation::getPredicateToBddMap() const {
    return expressionToBddMap;
}

std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& AbstractionInformation::getSourceSuccessorVariablePairs() const {
    return predicateDdVariables;
}

std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& AbstractionInformation::getExtendedSourceSuccessorVariablePairs()
    const {
    return extendedPredicateDdVariables;
}

storm::expressions::Variable const& AbstractionInformation::getBottomStateVariable(bool source) const {
    if (source) {
        return bottomStateVariables.first;
    } else {
        return bottomStateVariables.second;
    }
}

storm::dd::Bdd AbstractionInformation::getBottomStateBdd(bool source, bool negated) const {
    if (source) {
        if (negated) {
            return !bottomStateBdds.first;
        } else {
            return bottomStateBdds.first;
        }
    } else {
        if (negated) {
            return !bottomStateBdds.second;
        } else {
            return bottomStateBdds.second;
        }
    }
}

storm::dd::Bdd const& AbstractionInformation::encodePredicateAsSource(uint_fast64_t predicateIndex) const {
    return predicateBdds[predicateIndex].first;
}

storm::dd::Bdd const& AbstractionInformation::encodePredicateAsSuccessor(uint_fast64_t predicateIndex) const {
    return predicateBdds[predicateIndex].second;
}

storm::dd::Bdd const& AbstractionInformation::getPredicateIdentity(uint_fast64_t predicateIndex) const {
    return predicateIdentities[predicateIndex];
}

storm::expressions::Expression const& AbstractionInformation::getPredicateForDdVariableIndex(uint_fast64_t ddVariableIndex) const {
    auto indexIt = ddVariableIndexToPredicateIndexMap.find(ddVariableIndex);
    STORM_LOG_THROW(indexIt != ddVariableIndexToPredicateIndexMap.end(), storm::exceptions::InvalidOperationException, "Unknown DD variable index.");
    return predicates[indexIt->second];
}

std::vector<std::pair<storm::expressions::Variable, uint_fast64_t>> AbstractionInformation::declareNewVariables(
    std::vector<std::pair<storm::expressions::Variable, uint_fast64_t>> const& oldPredicates, std::set<uint_fast64_t> const& newPredicates) const {
    std::vector<std::pair<storm::expressions::Variable, uint_fast64_t>> result;

    auto oldIt = oldPredicates.begin();
    auto oldIte = oldPredicates.end();
    auto newIt = newPredicates.begin();
    auto newIte = newPredicates.end();

    for (; newIt != newIte; ++newIt) {
        if (oldIt == oldIte || oldIt->second != *newIt) {
            result.push_back(std::make_pair(expressionManager.get().declareFreshBooleanVariable(), *newIt));
        } else {
            ++oldIt;
        }
    }

    return result;
}

storm::dd::Bdd AbstractionInformation::encodeChoice(uint_fast64_t index, uint_fast64_t start, uint_fast64_t end,
                                                    std::vector<storm::dd::Bdd> const& variables) const {
    storm::dd::Bdd result = ddManager->getBddOne();
    for (uint_fast64_t bitIndex = end; bitIndex > start; --bitIndex) {
        if ((index & 1) != 0) {
            result &= variables[bitIndex - 1];
        } else {
            result &= !variables[bitIndex - 1];
        }
        index >>= 1;
    }
    STORM_LOG_ASSERT(!result.isZero(), "BDD encoding must not be zero.");
    return result;
}

uint_fast64_t AbstractionInformation::decodeChoice(storm::expressions::Valuation const& valuation, uint_fast64_t start, uint_fast64_t end,
                                                   std::vector<storm::expressions::Variable> const& variables) const {
    uint_fast64_t result = 0;
    for (uint_fast64_t variableIndex = start; variableIndex < end; ++variableIndex) {
        result <<= 1;
        if (valuation.getBooleanValue(variables[variableIndex])) {
            result |= 1;
        }
    }
    return result;
}

storm::storage::BitVector AbstractionInformation::decodeState(storm::dd::Bdd const& state) const {
    STORM_LOG_ASSERT(state.getNonZeroCount() == 1, "Wrong number of non-zero entries.");

    storm::storage::BitVector statePredicates(this->getNumberOfPredicates());

    storm::dd::Add<double> add = state.template toAdd<double>();
    auto it = add.begin();
    auto stateValuePair = *it;
    for (uint_fast64_t index = 0; index < this->getOrderedSourcePredicateVariables().size(); ++index) {
        auto const& successorVariable = this->getOrderedSourcePredicateVariables()[index];
        if (stateValuePair.first.getBooleanValue(successorVariable)) {
            statePredicates.set(index);
        }
    }

    return statePredicates;
}

template<typename ValueType>
std::map<uint_fast64_t, std::pair<storm::storage::BitVector, ValueType>> AbstractionInformation::decodeChoiceToUpdateSuccessorMapping(
    storm::dd::Bdd const& choice) const {
    std::map<uint_fast64_t, std::pair<storm::storage::BitVector, ValueType>> result;

    storm::dd::Add<ValueType> lowerChoiceAsAdd = choice.template toAdd<ValueType>();
    for (auto const& successorValuePair : lowerChoiceAsAdd) {
        uint_fast64_t updateIndex = this->decodeAux(successorValuePair.first, 0, this->getAuxVariableCount());

        storm::storage::BitVector successor(this->getNumberOfPredicates());
        for (uint_fast64_t index = 0; index < this->getOrderedSuccessorPredicateVariables().size(); ++index) {
            auto const& successorVariable = this->getOrderedSuccessorPredicateVariables()[index];
            if (successorValuePair.first.getBooleanValue(successorVariable)) {
                successor.set(index);
            }
        }

        result[updateIndex] = std::make_pair(successor, successorValuePair.second);
    }
    return result;
}

template<typename ValueType>
std::vector<std::map<uint_fast64_t, std::pair<storm::storage::BitVector, ValueType>>> AbstractionInformation::decodeChoicesToUpdateSuccessorMapping(
    std::set<storm::expressions::Variable> const& player2Variables, storm::dd::Bdd const& choices) const {
    std::vector<storm::dd::Bdd> splitChoices = choices.split(player2Variables);

    std::vector<std::map<uint_fast64_t, std::pair<storm::storage::BitVector, ValueType>>> result;
    for (auto const& choice : splitChoices) {
        result.emplace_back(this->template decodeChoiceToUpdateSuccessorMapping<ValueType>(choice));
    }

    return result;
}

std::tuple<storm::storage::BitVector, uint64_t, uint64_t> AbstractionInformation::decodeStatePlayer1ChoiceAndUpdate(
    storm::dd::Bdd const& stateChoiceAndUpdate) const {
    STORM_LOG_ASSERT(stateChoiceAndUpdate.getNonZeroCount() == 1, "Wrong number of non-zero entries.");

    storm::storage::BitVector statePredicates(this->getNumberOfPredicates());

    storm::dd::Add<double> add = stateChoiceAndUpdate.template toAdd<double>();
    auto it = add.begin();
    auto stateValuePair = *it;
    uint64_t choiceIndex = this->decodePlayer1Choice(stateValuePair.first, this->getPlayer1VariableCount());
    uint64_t updateIndex = this->decodeAux(stateValuePair.first, 0, this->getAuxVariableCount());
    for (uint_fast64_t index = 0; index < this->getOrderedSourcePredicateVariables().size(); ++index) {
        auto const& successorVariable = this->getOrderedSourcePredicateVariables()[index];

        if (stateValuePair.first.getBooleanValue(successorVariable)) {
            statePredicates.set(index);
        }
    }

    return std::make_tuple(statePredicates, choiceIndex, updateIndex);
}

std::pair<std::pair<storm::expressions::Variable, storm::expressions::Variable>, uint64_t> AbstractionInformation::addLocationVariables(
    storm::expressions::Variable const& locationExpressionVariable, uint64_t highestLocationIndex) {
    auto newMetaVariable = ddManager->addMetaVariable("loc_" + std::to_string(locationVariablePairs.size()), 0, highestLocationIndex);

    locationExpressionVariables.insert(locationExpressionVariable);
    locationExpressionToDdVariableMap.emplace(locationExpressionVariable, newMetaVariable);
    locationVariablePairs.emplace_back(newMetaVariable);
    allSourceLocationVariables.insert(newMetaVariable.first);
    sourceVariables.insert(newMetaVariable.first);
    allSuccessorLocationVariables.insert(newMetaVariable.second);
    successorVariables.insert(newMetaVariable.second);
    extendedPredicateDdVariables.emplace_back(newMetaVariable);
    allLocationIdentities &= ddManager->getIdentity(newMetaVariable.first, newMetaVariable.second);
    return std::make_pair(locationVariablePairs.back(), locationVariablePairs.size() - 1);
}

storm::expressions::Variable AbstractionInformation::getLocationVariable(uint64_t locationVariableIndex, bool source) const {
    if (source) {
        return locationVariablePairs[locationVariableIndex].first;
    } else {
        return locationVariablePairs[locationVariableIndex].second;
    }
}

std::set<storm::expressions::Variable> const& AbstractionInformation::getSourceLocationVariables() const {
    return allSourceLocationVariables;
}

std::set<storm::expressions::Variable> const& AbstractionInformation::getSuccessorLocationVariables() const {
    return allSuccessorLocationVariables;
}

storm::expressions::Variable const& AbstractionInformation::getDdLocationMetaVariable(storm::expressions::Variable const& locationExpressionVariable,
                                                                                      bool source) {
    auto const& metaVariablePair = locationExpressionToDdVariableMap.at(locationExpressionVariable);
    if (source) {
        return metaVariablePair.first;
    } else {
        return metaVariablePair.second;
    }
}

uint64_t AbstractionInformation::getNumberOfDdSourceLocationVariables() const {
    uint64_t result = 0;
    for (auto const& locationVariableToMetaVariablePair : locationExpressionToDdVariableMap) {
        result += ddManager->getMetaVariable(locationVariableToMetaVariablePair.second.first).getNumberOfDdVariables();
    }
    return result;
}

std::set<storm::expressions::Variable> const& AbstractionInformation::getLocationExpressionVariables() const {
    return locationExpressionVariables;
}

storm::dd::Bdd AbstractionInformation::encodeLocation(storm::expressions::Variable const& locationVariable, uint64_t locationIndex) const {
    return this->getDdManager().getEncoding(locationVariable, locationIndex);
}

template std::map<uint_fast64_t, std::pair<storm::storage::BitVector, double>> AbstractionInformation::decodeChoiceToUpdateSuccessorMapping(
    storm::dd::Bdd const& choice) const;
template std::map<uint_fast64_t, std::pair<storm::storage::BitVector, storm::RationalNumber>> AbstractionInformation::decodeChoiceToUpdateSuccessorMapping(
    storm::dd::Bdd const& choice) const;

template std::vector<std::map<uint_fast64_t, std::pair<storm::storage::BitVector, double>>> AbstractionInformation::decodeChoicesToUpdateSuccessorMapping(
    std::set<storm::expressions::Variable> const& player2Variables, storm::dd::Bdd const& choices) const;
template std::vector<std::map<uint_fast64_t, std::pair<storm::storage::BitVector, storm::RationalNumber>>>
AbstractionInformation::decodeChoicesToUpdateSuccessorMapping(std::set<storm::expressions::Variable> const& player2Variables,
                                                              storm::dd::Bdd const& choices) const;
}  // namespace abstraction
}  // namespace storm::gbar
