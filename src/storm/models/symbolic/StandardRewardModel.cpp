#include "storm/models/symbolic/StandardRewardModel.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"
#include "storm/exceptions/InvalidOperationException.h"

namespace storm {
namespace models {
namespace symbolic {
template<typename ValueType>
StandardRewardModel<ValueType>::StandardRewardModel(boost::optional<storm::dd::Add<ValueType>> const& stateRewardVector,
                                                    boost::optional<storm::dd::Add<ValueType>> const& stateActionRewardVector,
                                                    boost::optional<storm::dd::Add<ValueType>> const& transitionRewardMatrix)
    : optionalStateRewardVector(stateRewardVector),
      optionalStateActionRewardVector(stateActionRewardVector),
      optionalTransitionRewardMatrix(transitionRewardMatrix) {
    // Intentionally left empty.
}

template<typename ValueType>
bool StandardRewardModel<ValueType>::empty() const {
    return !(this->hasStateRewards() || this->hasStateActionRewards() || this->hasTransitionRewards());
}

template<typename ValueType>
bool StandardRewardModel<ValueType>::hasStateRewards() const {
    return static_cast<bool>(this->optionalStateRewardVector);
}

template<typename ValueType>
bool StandardRewardModel<ValueType>::hasOnlyStateRewards() const {
    return this->hasStateRewards() && !this->hasStateActionRewards() && !this->hasTransitionRewards();
}

template<typename ValueType>
storm::dd::Add<ValueType> const& StandardRewardModel<ValueType>::getStateRewardVector() const {
    return this->optionalStateRewardVector.get();
}

template<typename ValueType>
storm::dd::Add<ValueType>& StandardRewardModel<ValueType>::getStateRewardVector() {
    return this->optionalStateRewardVector.get();
}

template<typename ValueType>
boost::optional<storm::dd::Add<ValueType>> const& StandardRewardModel<ValueType>::getOptionalStateRewardVector() const {
    return this->optionalStateRewardVector;
}

template<typename ValueType>
bool StandardRewardModel<ValueType>::hasStateActionRewards() const {
    return static_cast<bool>(this->optionalStateActionRewardVector);
}

template<typename ValueType>
storm::dd::Add<ValueType> const& StandardRewardModel<ValueType>::getStateActionRewardVector() const {
    return this->optionalStateActionRewardVector.get();
}

template<typename ValueType>
storm::dd::Add<ValueType>& StandardRewardModel<ValueType>::getStateActionRewardVector() {
    return this->optionalStateActionRewardVector.get();
}

template<typename ValueType>
boost::optional<storm::dd::Add<ValueType>> const& StandardRewardModel<ValueType>::getOptionalStateActionRewardVector() const {
    return this->optionalStateActionRewardVector;
}

template<typename ValueType>
bool StandardRewardModel<ValueType>::hasTransitionRewards() const {
    return static_cast<bool>(this->optionalTransitionRewardMatrix);
}

template<typename ValueType>
storm::dd::Add<ValueType> const& StandardRewardModel<ValueType>::getTransitionRewardMatrix() const {
    return this->optionalTransitionRewardMatrix.get();
}

template<typename ValueType>
storm::dd::Add<ValueType>& StandardRewardModel<ValueType>::getTransitionRewardMatrix() {
    return this->optionalTransitionRewardMatrix.get();
}

template<typename ValueType>
boost::optional<storm::dd::Add<ValueType>> const& StandardRewardModel<ValueType>::getOptionalTransitionRewardMatrix() const {
    return this->optionalTransitionRewardMatrix;
}

template<typename ValueType>
storm::dd::Add<ValueType> StandardRewardModel<ValueType>::getTotalRewardVector(storm::dd::Add<ValueType> const& filterAdd,
                                                                               storm::dd::Add<ValueType> const& transitionMatrix,
                                                                               std::set<storm::expressions::Variable> const& columnVariables) const {
    storm::dd::Add<ValueType> result = transitionMatrix.getDdManager().template getAddZero<ValueType>();
    if (this->hasStateRewards()) {
        result += filterAdd * optionalStateRewardVector.get();
    }
    if (this->hasStateActionRewards()) {
        result += filterAdd * optionalStateActionRewardVector.get();
    }
    if (this->hasTransitionRewards()) {
        result += (transitionMatrix * this->getTransitionRewardMatrix()).sumAbstract(columnVariables);
    }
    return result;
}

template<typename ValueType>
storm::dd::Add<ValueType> StandardRewardModel<ValueType>::getTotalRewardVector(storm::dd::Add<ValueType> const& stateFilterAdd,
                                                                               storm::dd::Add<ValueType> const& choiceFilterAdd,
                                                                               storm::dd::Add<ValueType> const& transitionMatrix,
                                                                               std::set<storm::expressions::Variable> const& columnVariables) const {
    storm::dd::Add<ValueType> result = transitionMatrix.getDdManager().template getAddZero<ValueType>();
    if (this->hasStateRewards()) {
        result += stateFilterAdd * choiceFilterAdd * optionalStateRewardVector.get();
    }
    if (this->hasStateActionRewards()) {
        result += choiceFilterAdd * optionalStateActionRewardVector.get();
    }
    if (this->hasTransitionRewards()) {
        result += (transitionMatrix * this->getTransitionRewardMatrix()).sumAbstract(columnVariables);
    }
    return result;
}

template<typename ValueType>
storm::dd::Add<ValueType> StandardRewardModel<ValueType>::getTotalRewardVector(storm::dd::Add<ValueType> const& transitionMatrix,
                                                                               std::set<storm::expressions::Variable> const& columnVariables) const {
    storm::dd::Add<ValueType> result = transitionMatrix.getDdManager().template getAddZero<ValueType>();
    if (this->hasStateRewards()) {
        result += optionalStateRewardVector.get();
    }
    if (this->hasStateActionRewards()) {
        result += optionalStateActionRewardVector.get();
    }
    if (this->hasTransitionRewards()) {
        result += (transitionMatrix * this->getTransitionRewardMatrix()).sumAbstract(columnVariables);
    }
    return result;
}

template<typename ValueType>
storm::dd::Add<ValueType> StandardRewardModel<ValueType>::getTotalRewardVector(storm::dd::Add<ValueType> const& transitionMatrix,
                                                                               std::set<storm::expressions::Variable> const& columnVariables,
                                                                               storm::dd::Add<ValueType> const& weights, bool scaleTransAndActions) const {
    storm::dd::Add<ValueType> result = transitionMatrix.getDdManager().template getAddZero<ValueType>();
    if (this->hasStateRewards()) {
        result += optionalStateRewardVector.get();
    }
    if (this->hasStateActionRewards()) {
        result += optionalStateActionRewardVector.get() * weights;
    }
    if (this->hasTransitionRewards()) {
        if (scaleTransAndActions) {
            result += weights * (transitionMatrix * this->getTransitionRewardMatrix()).sumAbstract(columnVariables);
        } else {
            result += (transitionMatrix * this->getTransitionRewardMatrix()).sumAbstract(columnVariables);
        }
    }
    return result;
}

template<typename ValueType>
StandardRewardModel<ValueType>& StandardRewardModel<ValueType>::operator*=(storm::dd::Add<ValueType> const& filter) {
    if (this->hasStateRewards()) {
        this->optionalStateRewardVector.get() *= filter;
    }
    if (this->hasStateActionRewards()) {
        this->optionalStateActionRewardVector.get() *= filter;
    }
    if (this->hasTransitionRewards()) {
        this->optionalTransitionRewardMatrix.get() *= filter;
    }

    return *this;
}

template<typename ValueType>
StandardRewardModel<ValueType> StandardRewardModel<ValueType>::divideStateRewardVector(storm::dd::Add<ValueType> const& divisor) const {
    boost::optional<storm::dd::Add<ValueType>> modifiedStateRewardVector;
    if (this->hasStateRewards()) {
        modifiedStateRewardVector = this->optionalStateRewardVector.get() / divisor;
    }
    return StandardRewardModel<ValueType>(modifiedStateRewardVector, this->optionalStateActionRewardVector, this->optionalTransitionRewardMatrix);
}

template<typename ValueType>
void StandardRewardModel<ValueType>::reduceToStateBasedRewards(storm::dd::Add<ValueType> const& transitionMatrix,
                                                               std::set<storm::expressions::Variable> const& rowVariables,
                                                               std::set<storm::expressions::Variable> const& columnVariables, bool reduceToStateRewards) {
    if (this->hasTransitionRewards()) {
        if (this->hasStateActionRewards()) {
            this->optionalStateActionRewardVector.get() += transitionMatrix.multiplyMatrix(this->getTransitionRewardMatrix(), columnVariables);
            this->optionalTransitionRewardMatrix = boost::none;
        } else {
            this->optionalStateActionRewardVector = transitionMatrix.multiplyMatrix(this->getTransitionRewardMatrix(), columnVariables);
        }
    }

    if (reduceToStateRewards && this->hasStateActionRewards()) {
        STORM_LOG_THROW(this->getStateActionRewardVector().getContainedMetaVariables() == rowVariables, storm::exceptions::InvalidOperationException,
                        "The reduction to state rewards is only possible if the state-action rewards do not depend on nondeterminism variables.");
        if (this->hasStateRewards()) {
            this->optionalStateRewardVector = this->optionalStateRewardVector.get() + this->getStateActionRewardVector();
        } else {
            this->optionalStateRewardVector = this->getStateActionRewardVector();
        }
        this->optionalStateActionRewardVector = boost::none;
    }
}

template<typename ValueType>
template<typename NewValueType>
StandardRewardModel<NewValueType> StandardRewardModel<ValueType>::toValueType() const {
    return StandardRewardModel<NewValueType>(
        this->hasStateRewards() ? boost::make_optional(this->getStateRewardVector().template toValueType<NewValueType>()) : boost::none,
        this->hasStateActionRewards() ? boost::make_optional(this->getStateActionRewardVector().template toValueType<NewValueType>()) : boost::none,
        this->hasTransitionRewards() ? boost::make_optional(this->getTransitionRewardMatrix().template toValueType<NewValueType>()) : boost::none);
}

template class StandardRewardModel<double>;
template class StandardRewardModel<storm::RationalNumber>;
template class StandardRewardModel<storm::RationalFunction>;

template StandardRewardModel<double> StandardRewardModel<storm::RationalNumber>::toValueType() const;

}  // namespace symbolic
}  // namespace models
}  // namespace storm
