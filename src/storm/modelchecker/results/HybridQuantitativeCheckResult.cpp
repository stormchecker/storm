#include "storm/modelchecker/results/HybridQuantitativeCheckResult.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/dd/DdManager.h"
#include "storm/exceptions/InvalidOperationException.h"
#include "storm/exceptions/NotImplementedException.h"
#include "storm/modelchecker/results/ExplicitQuantitativeCheckResult.h"
#include "storm/modelchecker/results/SymbolicQualitativeCheckResult.h"
#include "storm/utility/constants.h"
#include "storm/utility/macros.h"

namespace storm {
namespace modelchecker {
template<typename ValueType>
HybridQuantitativeCheckResult<ValueType>::HybridQuantitativeCheckResult(storm::dd::Bdd const& reachableStates, storm::dd::Bdd const& symbolicStates,
                                                                        storm::dd::Add<ValueType> const& symbolicValues, storm::dd::Bdd const& explicitStates,
                                                                        storm::dd::Odd const& odd, std::vector<ValueType> const& explicitValues)
    : reachableStates(reachableStates),
      symbolicStates(symbolicStates),
      symbolicValues(symbolicValues),
      explicitStates(explicitStates),
      odd(odd),
      explicitValues(explicitValues) {
    // Intentionally left empty.
}

template<typename ValueType>
std::unique_ptr<CheckResult> HybridQuantitativeCheckResult<ValueType>::clone() const {
    return std::make_unique<HybridQuantitativeCheckResult<ValueType>>(this->reachableStates, this->symbolicStates, this->symbolicValues, this->explicitStates,
                                                                      this->odd, this->explicitValues);
}

template<typename ValueType>
std::unique_ptr<CheckResult> HybridQuantitativeCheckResult<ValueType>::compareAgainstBound(storm::logic::ComparisonType comparisonType,
                                                                                           ValueType const& bound) const {
    storm::dd::Bdd symbolicResult = symbolicStates;

    // First compute the symbolic part of the result.
    if (comparisonType == storm::logic::ComparisonType::Less) {
        symbolicResult &= symbolicValues.less(bound);
    } else if (comparisonType == storm::logic::ComparisonType::LessEqual) {
        symbolicResult &= symbolicValues.lessOrEqual(bound);
    } else if (comparisonType == storm::logic::ComparisonType::Greater) {
        symbolicResult &= symbolicValues.greater(bound);
    } else if (comparisonType == storm::logic::ComparisonType::GreaterEqual) {
        symbolicResult &= symbolicValues.greaterOrEqual(bound);
    }

    // Then translate the explicit part to a symbolic format and simultaneously to a qualitative result.
    symbolicResult |= storm::dd::Bdd::template fromVector<ValueType>(this->reachableStates.getDdManager(), this->explicitValues, this->odd,
                                                                     this->symbolicValues.getContainedMetaVariables(), comparisonType,
                                                                     storm::utility::convertNumber<ValueType>(bound));

    return std::unique_ptr<SymbolicQualitativeCheckResult>(new SymbolicQualitativeCheckResult(reachableStates, symbolicResult));
}

template<typename ValueType>
std::unique_ptr<CheckResult> HybridQuantitativeCheckResult<ValueType>::toExplicitQuantitativeCheckResult() const {
    storm::dd::Bdd allStates = symbolicStates || explicitStates;
    storm::dd::Odd allStatesOdd = allStates.createOdd();

    std::vector<ValueType> fullExplicitValues = symbolicValues.toVector(allStatesOdd);
    this->odd.expandExplicitVector(allStatesOdd, this->explicitValues, fullExplicitValues);
    return std::unique_ptr<CheckResult>(new ExplicitQuantitativeCheckResult<ValueType>(std::move(fullExplicitValues)));
}

template<typename ValueType>
bool HybridQuantitativeCheckResult<ValueType>::isHybrid() const {
    return true;
}

template<typename ValueType>
bool HybridQuantitativeCheckResult<ValueType>::isResultForAllStates() const {
    return (symbolicStates || explicitStates) == reachableStates;
}

template<typename ValueType>
bool HybridQuantitativeCheckResult<ValueType>::isHybridQuantitativeCheckResult() const {
    return true;
}

template<typename ValueType>
storm::dd::Bdd const& HybridQuantitativeCheckResult<ValueType>::getSymbolicStates() const {
    return symbolicStates;
}

template<typename ValueType>
storm::dd::Add<ValueType> const& HybridQuantitativeCheckResult<ValueType>::getSymbolicValueVector() const {
    return symbolicValues;
}

template<typename ValueType>
storm::dd::Bdd const& HybridQuantitativeCheckResult<ValueType>::getExplicitStates() const {
    return explicitStates;
}

template<typename ValueType>
storm::dd::Odd const& HybridQuantitativeCheckResult<ValueType>::getOdd() const {
    return odd;
}

template<typename ValueType>
std::vector<ValueType> const& HybridQuantitativeCheckResult<ValueType>::getExplicitValueVector() const {
    return explicitValues;
}

template<typename ValueType>
void print(std::ostream& out, ValueType const& value) {
    if (storm::utility::isInfinity(value)) {
        out << "inf";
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
std::ostream& HybridQuantitativeCheckResult<ValueType>::writeToStream(std::ostream& out) const {
    uint64_t totalNumberOfStates = this->symbolicStates.getNonZeroCount() + this->explicitStates.getNonZeroCount();
    bool minMaxSupported = std::is_same<ValueType, double>::value || std::is_same<ValueType, storm::RationalNumber>::value;
    bool printAsRange = false;

    if (totalNumberOfStates == 1) {
        if (this->symbolicStates.isZero()) {
            print(out, storm::utility::fromSentinel(*this->explicitValues.begin()));
        } else {
            print(out, storm::utility::fromSentinel(this->symbolicValues.sumAbstract(this->symbolicValues.getContainedMetaVariables()).getValue()));
        }
    } else if (totalNumberOfStates >= 10 && minMaxSupported) {
        printAsRange = true;
    } else {
        out << "{";
        bool first = true;
        if (!this->symbolicStates.isZero()) {
            if (this->symbolicValues.isZero()) {
                out << "0";
                first = false;
            } else {
                for (auto valuationValuePair : this->symbolicValues) {
                    if (!first) {
                        out << ", ";
                    } else {
                        first = false;
                    }
                    print(out, storm::utility::fromSentinel(valuationValuePair.second));
                }
                if (symbolicStates.getNonZeroCount() != this->symbolicValues.getNonZeroCount()) {
                    out << ", 0";
                }
            }
        }
        if (!this->explicitStates.isZero()) {
            for (auto const& element : this->explicitValues) {
                if (!first) {
                    out << ", ";
                } else {
                    first = false;
                }
                print(out, storm::utility::fromSentinel(element));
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
void HybridQuantitativeCheckResult<ValueType>::filter(QualitativeCheckResult const& filter) {
    STORM_LOG_THROW(filter.isSymbolicQualitativeCheckResult(), storm::exceptions::InvalidOperationException,
                    "Cannot filter hybrid check result with non-symbolic filter.");

    // First, we filter the symbolic values.
    this->symbolicStates = this->symbolicStates && filter.asSymbolicQualitativeCheckResult().getTruthValuesVector();
    this->symbolicValues *= symbolicStates.template toAdd<ValueType>();

    // Next, we filter the explicit values.

    // Start by computing the new set of states that is stored explictly and the corresponding ODD.
    this->explicitStates = this->explicitStates && filter.asSymbolicQualitativeCheckResult().getTruthValuesVector();
    storm::dd::Odd newOdd = explicitStates.createOdd();

    // Then compute the new vector of explicit values and set the new data fields.
    this->explicitValues = explicitStates.filterExplicitVector(this->odd, explicitValues);

    this->odd = newOdd;
}

template<typename ValueType>
typename HybridQuantitativeCheckResult<ValueType>::ExtendedValueType HybridQuantitativeCheckResult<ValueType>::getMin() const {
    // In order to not get false zeros, we need to set the values of all states whose values is not stored
    // symbolically to infinity.
    storm::dd::Add<ValueType> tmp = symbolicStates.ite(this->symbolicValues, reachableStates.getDdManager().getConstant(storm::utility::infinity<ValueType>()));
    ExtendedValueType min = storm::utility::fromSentinel(tmp.getMin());
    if (!explicitStates.isZero()) {
        for (auto const& element : explicitValues) {
            min = std::min(min, storm::utility::fromSentinel(element));
        }
    }
    return min;
}

template<typename ValueType>
typename HybridQuantitativeCheckResult<ValueType>::ExtendedValueType HybridQuantitativeCheckResult<ValueType>::getMax() const {
    ExtendedValueType max = storm::utility::fromSentinel(this->symbolicValues.getMax());
    if (!explicitStates.isZero()) {
        for (auto const& element : explicitValues) {
            max = std::max(max, storm::utility::fromSentinel(element));
        }
    }
    return max;
}

template<typename ValueType>
typename HybridQuantitativeCheckResult<ValueType>::ExtendedValueType HybridQuantitativeCheckResult<ValueType>::sum() const {
    // The sentinel has to be recognised before the symbolic leaves are added up: two of them would sum to twice the
    // sentinel, which is a value like any other. This goes away together with the sentinel on the decision diagram
    // leaves. The explicit values below are converted one by one and need no such guard.
    bool const hasInfiniteSymbolicValue = !symbolicValues.equals(symbolicValues.getDdManager().getConstant(storm::utility::infinity<ValueType>())).isZero();
    ExtendedValueType sum = hasInfiniteSymbolicValue
                                ? storm::utility::positiveInfinity<ValueType>()
                                : storm::utility::fromSentinel(symbolicValues.sumAbstract(symbolicValues.getContainedMetaVariables()).getValue());
    for (auto const& value : explicitValues) {
        sum += storm::utility::fromSentinel(value);
    }
    return sum;
}

template<typename ValueType>
typename HybridQuantitativeCheckResult<ValueType>::ExtendedValueType HybridQuantitativeCheckResult<ValueType>::average() const {
    return this->sum() / storm::utility::convertNumber<ExtendedValueType>((symbolicStates || explicitStates).getNonZeroCount());
}

template<typename ValueType>
void HybridQuantitativeCheckResult<ValueType>::oneMinus() {
    storm::dd::Add<ValueType> one = symbolicValues.getDdManager().template getAddOne<ValueType>();
    storm::dd::Add<ValueType> zero = symbolicValues.getDdManager().template getAddZero<ValueType>();
    symbolicValues = symbolicStates.ite(one - symbolicValues, zero);

    for (auto& element : explicitValues) {
        element = storm::utility::one<ValueType>() - element;
    }
}

// Explicitly instantiate the class.
template class HybridQuantitativeCheckResult<double>;
template class HybridQuantitativeCheckResult<storm::RationalNumber>;
template class HybridQuantitativeCheckResult<storm::RationalFunction>;
}  // namespace modelchecker
}  // namespace storm
