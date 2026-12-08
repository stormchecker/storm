#include "storm/modelchecker/results/SymbolicQuantitativeCheckResult.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/dd/DdManager.h"
#include "storm/exceptions/InvalidOperationException.h"
#include "storm/modelchecker/results/SymbolicQualitativeCheckResult.h"
#include "storm/utility/constants.h"
#include "storm/utility/macros.h"

namespace storm {
namespace modelchecker {
template<typename ValueType>
SymbolicQuantitativeCheckResult<ValueType>::SymbolicQuantitativeCheckResult(storm::dd::Bdd const& reachableStates, storm::dd::Add<ValueType> const& values)
    : reachableStates(reachableStates), states(reachableStates), values(values) {
    // Intentionally left empty.
}

template<typename ValueType>
SymbolicQuantitativeCheckResult<ValueType>::SymbolicQuantitativeCheckResult(storm::dd::Bdd const& reachableStates, storm::dd::Bdd const& states,
                                                                            storm::dd::Add<ValueType> const& values)
    : reachableStates(reachableStates), states(states), values(values) {
    // Intentionally left empty.
}

template<typename ValueType>
SymbolicQuantitativeCheckResult<ValueType>::SymbolicQuantitativeCheckResult(SymbolicQualitativeCheckResult const& other)
    : reachableStates(other.getReachableStates()), states(other.getStates()), values(other.getTruthValuesVector().template toAdd<ValueType>()) {
    // Intentionally left empty.
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicQuantitativeCheckResult<ValueType>::clone() const {
    return std::make_unique<SymbolicQuantitativeCheckResult<ValueType>>(this->reachableStates, this->states, this->values);
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicQuantitativeCheckResult<ValueType>::compareAgainstBound(storm::logic::ComparisonType comparisonType,
                                                                                             ValueType const& bound) const {
    storm::dd::Bdd states = this->states;
    if (comparisonType == storm::logic::ComparisonType::Less) {
        states &= values.less(bound);
    } else if (comparisonType == storm::logic::ComparisonType::LessEqual) {
        states &= values.lessOrEqual(bound);
    } else if (comparisonType == storm::logic::ComparisonType::Greater) {
        states &= values.greater(bound);
    } else if (comparisonType == storm::logic::ComparisonType::GreaterEqual) {
        states &= values.greaterOrEqual(bound);
    }
    return std::unique_ptr<SymbolicQualitativeCheckResult>(new SymbolicQualitativeCheckResult(reachableStates, this->states, states));
}

template<typename ValueType>
bool SymbolicQuantitativeCheckResult<ValueType>::isSymbolic() const {
    return true;
}

template<typename ValueType>
bool SymbolicQuantitativeCheckResult<ValueType>::isResultForAllStates() const {
    return states == reachableStates;
}

template<typename ValueType>
bool SymbolicQuantitativeCheckResult<ValueType>::isSymbolicQuantitativeCheckResult() const {
    return true;
}

template<typename ValueType>
storm::dd::Add<ValueType> const& SymbolicQuantitativeCheckResult<ValueType>::getValueVector() const {
    return values;
}

template<typename ValueType>
storm::dd::Bdd const& SymbolicQuantitativeCheckResult<ValueType>::getStates() const {
    return states;
}

template<typename ValueType>
storm::dd::Bdd const& SymbolicQuantitativeCheckResult<ValueType>::getReachableStates() const {
    return reachableStates;
}

template<typename ValueType>
void print(std::ostream& out, ValueType const& value) {
    if (storm::utility::isInfinity(value)) {
        out << "inf";
    } else if (storm::utility::isNegativeInfinity(value)) {
        out << "-inf";
    } else {
        out << value;
        if (std::is_same_v<ValueType, storm::RationalNumber> || std::is_same_v<ValueType, storm::ExtendedRationalNumber>) {
            out << " (approx. " << storm::utility::convertNumber<double>(value) << ")";
        }
    }
}

template<typename ValueType>
void printRange(std::ostream& out, ValueType const& min, ValueType const& max) {
    out << "[";
    print(out, min);
    out << ", ";
    print(out, max);
    out << "]";
    if (std::is_same_v<ValueType, storm::RationalNumber> || std::is_same_v<ValueType, storm::ExtendedRationalNumber>) {
        out << " (approx. [";
        if (storm::utility::isInfinity(min)) {
            out << "inf";
        } else {
            out << storm::utility::convertNumber<double>(min);
        }
        out << ", ";
        if (storm::utility::isInfinity(max)) {
            out << "inf";
        } else {
            out << storm::utility::convertNumber<double>(max);
        }
        out << "])";
    }
    out << " (range)";
}

template<typename ValueType>
std::ostream& SymbolicQuantitativeCheckResult<ValueType>::writeToStream(std::ostream& out) const {
    uint64_t totalNumberOfStates = states.getNonZeroCount();
    bool minMaxSupported = std::is_same<ValueType, double>::value || std::is_same<ValueType, storm::RationalNumber>::value;
    bool printAsRange = false;

    if (totalNumberOfStates == 1) {
        print(out, storm::utility::fromSentinel(this->values.sumAbstract(this->values.getContainedMetaVariables()).getValue()));
    } else if (states.getNonZeroCount() >= 10 || !minMaxSupported) {
        printAsRange = true;
    } else {
        out << "{";
        if (this->values.isZero()) {
            out << "0";
        } else {
            bool first = true;
            for (auto valuationValuePair : this->values) {
                if (!first) {
                    out << ", ";
                } else {
                    first = false;
                }
                print(out, storm::utility::fromSentinel(valuationValuePair.second));
            }
            if (states.getNonZeroCount() != this->values.getNonZeroCount()) {
                out << ", 0";
            }
        }
        out << "}";
    }

    if (printAsRange) {
        printRange(out, this->getMin(), this->getMax());
    }
    return out;
}

template<typename ValueType>
void SymbolicQuantitativeCheckResult<ValueType>::filter(QualitativeCheckResult const& filter) {
    STORM_LOG_THROW(filter.isSymbolicQualitativeCheckResult(), storm::exceptions::InvalidOperationException,
                    "Cannot filter symbolic check result with non-symbolic filter.");
    this->states &= filter.asSymbolicQualitativeCheckResult().getTruthValuesVector();
    this->values *= filter.asSymbolicQualitativeCheckResult().getTruthValuesVector().template toAdd<ValueType>();
}

template<typename ValueType>
typename SymbolicQuantitativeCheckResult<ValueType>::ExtendedValueType SymbolicQuantitativeCheckResult<ValueType>::getMin() const {
    // In order to not get false zeros, we need to set the values of all states whose values is not stored
    // symbolically to infinity.
    return storm::utility::fromSentinel(states.ite(this->values, states.getDdManager().getConstant(storm::utility::infinity<ValueType>())).getMin());
}

template<typename ValueType>
typename SymbolicQuantitativeCheckResult<ValueType>::ExtendedValueType SymbolicQuantitativeCheckResult<ValueType>::getMax() const {
    return storm::utility::fromSentinel(this->values.getMax());
}

template<typename ValueType>
typename SymbolicQuantitativeCheckResult<ValueType>::ExtendedValueType SymbolicQuantitativeCheckResult<ValueType>::average() const {
    return this->sum() / storm::utility::convertNumber<ExtendedValueType>(this->states.getNonZeroCount());
}

template<typename ValueType>
typename SymbolicQuantitativeCheckResult<ValueType>::ExtendedValueType SymbolicQuantitativeCheckResult<ValueType>::sum() const {
    // The sentinel has to be recognised before the leaves are added up: two of them would sum to twice the sentinel,
    // which is a value like any other. This goes away together with the sentinel on the decision diagram leaves.
    if (!this->values.equals(this->values.getDdManager().getConstant(storm::utility::infinity<ValueType>())).isZero()) {
        return storm::utility::positiveInfinity<ValueType>();
    }
    return storm::utility::fromSentinel(this->values.sumAbstract(this->values.getContainedMetaVariables()).getValue());
}

template<typename ValueType>
void SymbolicQuantitativeCheckResult<ValueType>::oneMinus() {
    storm::dd::Add<ValueType> one = values.getDdManager().template getAddOne<ValueType>();
    values = one - values;
}

// Explicitly instantiate the class.
template class SymbolicQuantitativeCheckResult<double>;
template class SymbolicQuantitativeCheckResult<storm::RationalNumber>;
template class SymbolicQuantitativeCheckResult<storm::RationalFunction>;
}  // namespace modelchecker
}  // namespace storm
