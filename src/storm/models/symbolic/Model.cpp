#include "storm/models/symbolic/Model.h"

#include <boost/algorithm/string/join.hpp>

#include "storm/adapters/AddExpressionAdapter.h"
#include "storm/adapters/IntervalForward.h"
#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/exceptions/IllegalArgumentException.h"
#include "storm/exceptions/InvalidOperationException.h"
#include "storm/exceptions/NotSupportedException.h"
#include "storm/exceptions/WrongFormatException.h"
#include "storm/models/symbolic/Ctmc.h"
#include "storm/models/symbolic/Dtmc.h"
#include "storm/models/symbolic/MarkovAutomaton.h"
#include "storm/models/symbolic/Mdp.h"
#include "storm/models/symbolic/StandardRewardModel.h"
#include "storm/models/symbolic/StochasticTwoPlayerGame.h"
#include "storm/utility/NumberTraits.h"
#include "storm/utility/constants.h"
#include "storm/utility/dd.h"
#include "storm/utility/macros.h"

namespace storm {
namespace models {
namespace symbolic {
template<typename ValueType>
Model<ValueType>::Model(storm::models::ModelType const& modelType, std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates,
                        storm::dd::Bdd initialStates, storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix,
                        std::set<storm::expressions::Variable> const& rowVariables,
                        std::shared_ptr<storm::adapters::AddExpressionAdapter<ValueType>> rowExpressionAdapter,
                        std::set<storm::expressions::Variable> const& columnVariables,
                        std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
                        std::map<std::string, storm::expressions::Expression> labelToExpressionMap,
                        std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : storm::models::Model<ValueType>(modelType),
      manager(manager),
      reachableStates(reachableStates),
      transitionMatrix(transitionMatrix),
      rowVariables(rowVariables),
      rowExpressionAdapter(rowExpressionAdapter),
      columnVariables(columnVariables),
      rowColumnMetaVariablePairs(rowColumnMetaVariablePairs),
      labelToExpressionMap(labelToExpressionMap),
      rewardModels(rewardModels) {
    this->labelToBddMap.emplace("init", initialStates);
    this->labelToBddMap.emplace("deadlock", deadlockStates);
}

template<typename ValueType>
Model<ValueType>::Model(storm::models::ModelType const& modelType, std::shared_ptr<storm::dd::DdManager> manager, storm::dd::Bdd reachableStates,
                        storm::dd::Bdd initialStates, storm::dd::Bdd deadlockStates, storm::dd::Add<ValueType> transitionMatrix,
                        std::set<storm::expressions::Variable> const& rowVariables, std::set<storm::expressions::Variable> const& columnVariables,
                        std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs,
                        std::map<std::string, storm::dd::Bdd> labelToBddMap, std::unordered_map<std::string, RewardModelType> const& rewardModels)
    : storm::models::Model<ValueType>(modelType),
      manager(manager),
      reachableStates(reachableStates),
      transitionMatrix(transitionMatrix),
      rowVariables(rowVariables),
      rowExpressionAdapter(nullptr),
      columnVariables(columnVariables),
      rowColumnMetaVariablePairs(rowColumnMetaVariablePairs),
      labelToBddMap(labelToBddMap),
      rewardModels(rewardModels) {
    STORM_LOG_THROW(this->labelToBddMap.find("init") == this->labelToBddMap.end(), storm::exceptions::WrongFormatException, "Illegal custom label 'init'.");
    STORM_LOG_THROW(this->labelToBddMap.find("deadlock") == this->labelToBddMap.end(), storm::exceptions::WrongFormatException,
                    "Illegal custom label 'deadlock'.");
    this->labelToBddMap.emplace("init", initialStates);
    this->labelToBddMap.emplace("deadlock", deadlockStates);
}

template<typename ValueType>
uint_fast64_t Model<ValueType>::getNumberOfStates() const {
    return reachableStates.getNonZeroCount();
}

template<typename ValueType>
uint_fast64_t Model<ValueType>::getNumberOfTransitions() const {
    return transitionMatrix.getNonZeroCount();
}

template<typename ValueType>
uint_fast64_t Model<ValueType>::getNumberOfChoices() const {
    return reachableStates.getNonZeroCount();
}

template<typename ValueType>
storm::dd::DdManager& Model<ValueType>::getManager() const {
    return *manager;
}

template<typename ValueType>
std::shared_ptr<storm::dd::DdManager> const& Model<ValueType>::getManagerAsSharedPointer() const {
    return manager;
}

template<typename ValueType>
storm::dd::Bdd const& Model<ValueType>::getReachableStates() const {
    return reachableStates;
}

template<typename ValueType>
storm::dd::Bdd const& Model<ValueType>::getInitialStates() const {
    return labelToBddMap.at("init");
}

template<typename ValueType>
storm::dd::Bdd const& Model<ValueType>::getDeadlockStates() const {
    return labelToBddMap.at("deadlock");
}

template<typename ValueType>
storm::dd::Bdd Model<ValueType>::getStates(std::string const& label) const {
    // First check whether we have a BDD for this label.
    auto bddIt = labelToBddMap.find(label);
    if (bddIt != labelToBddMap.end()) {
        return bddIt->second;
    } else {
        // If not, check for an expression we can translate.
        auto expressionIt = labelToExpressionMap.find(label);
        STORM_LOG_THROW(expressionIt != labelToExpressionMap.end(), storm::exceptions::IllegalArgumentException,
                        "The label " << label << " is invalid for the labeling of the model.");
        return this->getStates(expressionIt->second);
    }
}

template<typename ValueType>
storm::expressions::Expression Model<ValueType>::getExpression(std::string const& label) const {
    auto expressionIt = labelToExpressionMap.find(label);
    STORM_LOG_THROW(expressionIt != labelToExpressionMap.end(), storm::exceptions::IllegalArgumentException,
                    "Cannot retrieve the expression for the label " << label << ".");
    return expressionIt->second;
}

template<typename ValueType>
storm::dd::Bdd Model<ValueType>::getStates(storm::expressions::Expression const& expression) const {
    if (expression.isTrue()) {
        return this->getReachableStates();
    } else if (expression.isFalse()) {
        return manager->getBddZero();
    }

    // Look up the string equivalent of the expression.
    std::stringstream stream;
    stream << expression;
    auto bddIt = labelToBddMap.find(stream.str());
    if (bddIt != labelToBddMap.end()) {
        return bddIt->second;
    }

    // Finally try to translate the expression with an adapter.
    STORM_LOG_THROW(rowExpressionAdapter != nullptr, storm::exceptions::InvalidOperationException,
                    "Cannot create BDD for expression without expression adapter.");
    return rowExpressionAdapter->translateExpression(expression).toBdd() && this->reachableStates;
}

template<typename ValueType>
bool Model<ValueType>::hasLabel(std::string const& label) const {
    auto bddIt = labelToBddMap.find(label);
    if (bddIt != labelToBddMap.end()) {
        return true;
    }

    auto expressionIt = labelToExpressionMap.find(label);
    if (expressionIt != labelToExpressionMap.end()) {
        return true;
    } else {
        return false;
    }
}

template<typename ValueType>
storm::dd::Add<ValueType> const& Model<ValueType>::getTransitionMatrix() const {
    return transitionMatrix;
}

template<typename ValueType>
storm::dd::Add<ValueType>& Model<ValueType>::getTransitionMatrix() {
    return transitionMatrix;
}

template<typename ValueType>
storm::dd::Bdd Model<ValueType>::getQualitativeTransitionMatrix(bool) const {
    return this->getTransitionMatrix().notZero();
}

template<typename ValueType>
std::set<storm::expressions::Variable> const& Model<ValueType>::getRowVariables() const {
    return rowVariables;
}

template<typename ValueType>
std::set<storm::expressions::Variable> const& Model<ValueType>::getColumnVariables() const {
    return columnVariables;
}

template<typename ValueType>
std::set<storm::expressions::Variable> Model<ValueType>::getRowAndNondeterminismVariables() const {
    std::set<storm::expressions::Variable> result;
    std::set_union(this->getRowVariables().begin(), this->getRowVariables().end(), this->getNondeterminismVariables().begin(),
                   this->getNondeterminismVariables().end(), std::inserter(result, result.begin()));
    return result;
}

template<typename ValueType>
std::set<storm::expressions::Variable> Model<ValueType>::getColumnAndNondeterminismVariables() const {
    std::set<storm::expressions::Variable> result;
    std::set_union(this->getColumnVariables().begin(), this->getColumnVariables().end(), this->getNondeterminismVariables().begin(),
                   this->getNondeterminismVariables().end(), std::inserter(result, result.begin()));
    return result;
}

template<typename ValueType>
std::set<storm::expressions::Variable> const& Model<ValueType>::getNondeterminismVariables() const {
    return emptyVariableSet;
}

template<typename ValueType>
std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& Model<ValueType>::getRowColumnMetaVariablePairs() const {
    return rowColumnMetaVariablePairs;
}

template<typename ValueType>
std::map<std::string, storm::expressions::Expression> const& Model<ValueType>::getLabelToExpressionMap() const {
    return labelToExpressionMap;
}

template<typename ValueType>
std::map<std::string, storm::dd::Bdd> const& Model<ValueType>::getLabelToBddMap() const {
    return labelToBddMap;
}

template<typename ValueType>
storm::dd::Add<ValueType> Model<ValueType>::getRowColumnIdentity() const {
    return (storm::utility::dd::getRowColumnDiagonal(this->getManager(), this->getRowColumnMetaVariablePairs()) && this->getReachableStates())
        .template toAdd<ValueType>();
}

template<typename ValueType>
bool Model<ValueType>::hasRewardModel(std::string const& rewardModelName) const {
    return this->rewardModels.find(rewardModelName) != this->rewardModels.end();
}

template<typename ValueType>
typename Model<ValueType>::RewardModelType const& Model<ValueType>::getRewardModel(std::string const& rewardModelName) const {
    auto it = this->rewardModels.find(rewardModelName);
    if (it == this->rewardModels.end()) {
        if (rewardModelName.empty()) {
            if (this->hasUniqueRewardModel()) {
                return this->getUniqueRewardModel();
            } else {
                STORM_LOG_THROW(false, storm::exceptions::IllegalArgumentException,
                                "Unable to refer to default reward model, because there is no default model or it is not unique.");
            }
        } else {
            STORM_LOG_THROW(false, storm::exceptions::IllegalArgumentException, "The requested reward model '" << rewardModelName << "' does not exist.");
        }
    }
    return it->second;
}

template<typename ValueType>
typename Model<ValueType>::RewardModelType const& Model<ValueType>::getUniqueRewardModel() const {
    STORM_LOG_THROW(this->hasUniqueRewardModel(), storm::exceptions::InvalidOperationException,
                    "Cannot retrieve unique reward model, because there is no unique one.");
    return this->rewardModels.cbegin()->second;
}

template<typename ValueType>
std::string const& Model<ValueType>::getUniqueRewardModelName() const {
    STORM_LOG_THROW(this->hasUniqueRewardModel(), storm::exceptions::InvalidOperationException,
                    "Cannot retrieve name of unique reward model, because there is no unique one.");
    return this->rewardModels.cbegin()->first;
}

template<typename ValueType>
typename Model<ValueType>::RewardModelType& Model<ValueType>::getUniqueRewardModel() {
    STORM_LOG_THROW(this->hasUniqueRewardModel(), storm::exceptions::InvalidOperationException,
                    "Cannot retrieve unique reward model, because there is no unique one.");
    return this->rewardModels.begin()->second;
}

template<typename ValueType>
bool Model<ValueType>::hasUniqueRewardModel() const {
    return this->rewardModels.size() == 1;
}

template<typename ValueType>
bool Model<ValueType>::hasRewardModel() const {
    return !this->rewardModels.empty();
}

template<typename ValueType>
std::unordered_map<std::string, typename Model<ValueType>::RewardModelType>& Model<ValueType>::getRewardModels() {
    return this->rewardModels;
}

template<typename ValueType>
std::unordered_map<std::string, typename Model<ValueType>::RewardModelType> const& Model<ValueType>::getRewardModels() const {
    return this->rewardModels;
}

template<typename ValueType>
void Model<ValueType>::printModelInformationToStream(std::ostream& out) const {
    this->printModelInformationHeaderToStream(out);
    this->printModelInformationFooterToStream(out);
}

template<typename ValueType>
std::vector<std::string> Model<ValueType>::getLabels() const {
    std::vector<std::string> labels;
    for (auto const& entry : labelToExpressionMap) {
        labels.push_back(entry.first);
    }
    return labels;
}

template<typename ValueType>
void Model<ValueType>::printModelInformationHeaderToStream(std::ostream& out) const {
    out << "-------------------------------------------------------------- \n";
    out << "Model type: \t" << (storm::IsIntervalType<ValueType> ? "I" : "") << this->getType() << " (symbolic)\n";
    out << "States: \t" << this->getNumberOfStates() << " (" << reachableStates.getNodeCount() << " nodes)\n";
    out << "Transitions: \t" << this->getNumberOfTransitions() << " (" << transitionMatrix.getNodeCount() << " nodes)\n";
}

template<typename ValueType>
void Model<ValueType>::printModelInformationFooterToStream(std::ostream& out) const {
    this->printRewardModelsInformationToStream(out);
    this->printDdVariableInformationToStream(out);
    out << "\nLabels: \t" << (this->labelToExpressionMap.size() + this->labelToBddMap.size()) << '\n';
    for (auto const& label : labelToBddMap) {
        out << "   * " << label.first << " -> " << label.second.getNonZeroCount() << " state(s) (" << label.second.getNodeCount() << " nodes)\n";
    }
    for (auto const& label : labelToExpressionMap) {
        out << "   * " << label.first << '\n';
    }
    out << "-------------------------------------------------------------- \n";
}

template<typename ValueType>
void Model<ValueType>::printRewardModelsInformationToStream(std::ostream& out) const {
    if (this->rewardModels.size()) {
        std::vector<std::string> rewardModelNames;
        std::for_each(this->rewardModels.cbegin(), this->rewardModels.cend(),
                      [&rewardModelNames](typename std::pair<std::string, RewardModelType> const& nameRewardModelPair) {
                          if (nameRewardModelPair.first.empty()) {
                              rewardModelNames.push_back("(default)");
                          } else {
                              rewardModelNames.push_back(nameRewardModelPair.first);
                          }
                      });
        out << "Reward Models:  " << boost::join(rewardModelNames, ", ") << '\n';
    } else {
        out << "Reward Models:  none\n";
    }
}

template<typename ValueType>
void Model<ValueType>::printDdVariableInformationToStream(std::ostream& out) const {
    uint_fast64_t rowVariableCount = 0;
    for (auto const& metaVariable : this->rowVariables) {
        rowVariableCount += this->getManager().getMetaVariable(metaVariable).getNumberOfDdVariables();
    }
    uint_fast64_t columnVariableCount = 0;
    for (auto const& metaVariable : this->columnVariables) {
        columnVariableCount += this->getManager().getMetaVariable(metaVariable).getNumberOfDdVariables();
    }

    out << "Variables: \t"
        << "rows: " << this->rowVariables.size() << " meta variables (" << rowVariableCount << " DD variables)"
        << ", columns: " << this->columnVariables.size() << " meta variables (" << columnVariableCount << " DD variables)";
}

template<typename ValueType>
std::shared_ptr<storm::adapters::AddExpressionAdapter<ValueType>> const& Model<ValueType>::getRowExpressionAdapter() const {
    return this->rowExpressionAdapter;
}

template<typename ValueType>
bool Model<ValueType>::isSymbolicModel() const {
    return true;
}

template<typename ValueType>
std::optional<storm::dd::DdType> Model<ValueType>::getDdType() const {
    return this->getManager().getDdType();
}

template<typename ValueType>
bool Model<ValueType>::isExact() const {
    return storm::NumberTraits<ValueType>::IsExact;
}

template<typename ValueType>
bool Model<ValueType>::supportsParameters() const {
    return std::is_same<ValueType, storm::RationalFunction>::value;
}

template<typename ValueType>
void Model<ValueType>::writeDotToFile(std::string const& filename) const {
    this->getTransitionMatrix().exportToDot(filename, true);
    this->getInitialStates().exportToDot(filename, true);
    for (auto const& lab : this->getLabels()) {
        this->getStates(lab).exportToDot(filename, true);
    }
}

template<typename ValueType>
bool Model<ValueType>::hasParameters() const {
    if (!this->supportsParameters()) {
        return false;
    }
    // Check for parameters
    for (auto it = this->getTransitionMatrix().begin(false); it != this->getTransitionMatrix().end(); ++it) {
        if (!storm::utility::isConstant((*it).second)) {
            return true;
        }
    }
    // Only constant values present
    return false;
}

template<typename ValueType>
void Model<ValueType>::addParameters(std::set<storm::RationalFunctionVariable> const& parameters) {
    STORM_LOG_THROW(false, storm::exceptions::NotSupportedException, "This value type does not support parameters.");
}

template<typename ValueType>
std::set<storm::RationalFunctionVariable> const& Model<ValueType>::getParameters() const {
    STORM_LOG_THROW(false, storm::exceptions::NotSupportedException, "This value type does not support parameters.");
}

template<>
void Model<storm::RationalFunction>::addParameters(std::set<storm::RationalFunctionVariable> const& parameters) {
    this->parameters.insert(parameters.begin(), parameters.end());
}

template<>
std::set<storm::RationalFunctionVariable> const& Model<storm::RationalFunction>::getParameters() const {
    return parameters;
}

template<typename ValueType>
template<typename NewValueType>
typename std::enable_if<!std::is_same<ValueType, NewValueType>::value, std::shared_ptr<Model<NewValueType>>>::type Model<ValueType>::toValueType() const {
    STORM_LOG_TRACE("Converting value type of symbolic model from " << typeid(ValueType).name() << " to " << typeid(NewValueType).name() << ".");

    // Make a huge branching here as we cannot make a templated function virtual.
    if (this->getType() == storm::models::ModelType::Dtmc) {
        return this->template as<storm::models::symbolic::Dtmc<ValueType>>()->template toValueType<NewValueType>();
    } else if (this->getType() == storm::models::ModelType::Ctmc) {
        return this->template as<storm::models::symbolic::Ctmc<ValueType>>()->template toValueType<NewValueType>();
    } else if (this->getType() == storm::models::ModelType::Mdp) {
        return this->template as<storm::models::symbolic::Mdp<ValueType>>()->template toValueType<NewValueType>();
    } else if (this->getType() == storm::models::ModelType::MarkovAutomaton) {
        return this->template as<storm::models::symbolic::MarkovAutomaton<ValueType>>()->template toValueType<NewValueType>();
    } else if (this->getType() == storm::models::ModelType::S2pg) {
        return this->template as<storm::models::symbolic::StochasticTwoPlayerGame<ValueType>>()->template toValueType<NewValueType>();
    }

    STORM_LOG_WARN("Could not convert value type of model.");
    return nullptr;
}

template<typename ValueType>
template<typename NewValueType>
typename std::enable_if<std::is_same<ValueType, NewValueType>::value, std::shared_ptr<Model<NewValueType>>>::type Model<ValueType>::toValueType() const {
    // Make a huge branching here as we cannot make a templated function virtual.
    if (this->getType() == storm::models::ModelType::Dtmc) {
        return std::make_shared<storm::models::symbolic::Dtmc<ValueType>>(*this->template as<storm::models::symbolic::Dtmc<ValueType>>());
    } else if (this->getType() == storm::models::ModelType::Ctmc) {
        return std::make_shared<storm::models::symbolic::Ctmc<ValueType>>(*this->template as<storm::models::symbolic::Ctmc<ValueType>>());
    } else if (this->getType() == storm::models::ModelType::Mdp) {
        return std::make_shared<storm::models::symbolic::Mdp<ValueType>>(*this->template as<storm::models::symbolic::Mdp<ValueType>>());
    } else if (this->getType() == storm::models::ModelType::MarkovAutomaton) {
        return std::make_shared<storm::models::symbolic::MarkovAutomaton<ValueType>>(*this->template as<storm::models::symbolic::MarkovAutomaton<ValueType>>());
    } else if (this->getType() == storm::models::ModelType::S2pg) {
        return std::make_shared<storm::models::symbolic::StochasticTwoPlayerGame<ValueType>>(
            *this->template as<storm::models::symbolic::StochasticTwoPlayerGame<ValueType>>());
    }

    STORM_LOG_WARN("Could not convert value type of model.");
    return nullptr;
}

// Explicitly instantiate the template class.
template class Model<double>;
template class Model<storm::RationalNumber>;
template class Model<storm::RationalFunction>;
template typename std::enable_if<std::is_same<double, double>::value, std::shared_ptr<Model<double>>>::type Model<double>::toValueType<double>() const;

template typename std::enable_if<std::is_same<storm::RationalNumber, storm::RationalNumber>::value, std::shared_ptr<Model<storm::RationalNumber>>>::type
Model<storm::RationalNumber>::toValueType<storm::RationalNumber>() const;
template typename std::enable_if<std::is_same<storm::RationalFunction, storm::RationalFunction>::value, std::shared_ptr<Model<storm::RationalFunction>>>::type
Model<storm::RationalFunction>::toValueType<storm::RationalFunction>() const;
template typename std::enable_if<!std::is_same<storm::RationalNumber, double>::value, std::shared_ptr<Model<double>>>::type
Model<storm::RationalNumber>::toValueType<double>() const;

}  // namespace symbolic
}  // namespace models
}  // namespace storm
