#include "storm/modelchecker/results/SymbolicParetoCurveCheckResult.h"

#include "storm/adapters/RationalNumberAdapter.h"
#include "storm/dd/DdManager.h"
#include "storm/exceptions/InvalidOperationException.h"
#include "storm/modelchecker/results/SymbolicQualitativeCheckResult.h"
#include "storm/utility/macros.h"

namespace storm {
namespace modelchecker {
template<typename ValueType>
SymbolicParetoCurveCheckResult<ValueType>::SymbolicParetoCurveCheckResult() {
    // Intentionally left empty.
}

template<typename ValueType>
SymbolicParetoCurveCheckResult<ValueType>::SymbolicParetoCurveCheckResult(
    storm::dd::Bdd const& state, std::vector<typename ParetoCurveCheckResult<ValueType>::ExtendedPointType> const& points,
    typename ParetoCurveCheckResult<ValueType>::polytope_type const& underApproximation,
    typename ParetoCurveCheckResult<ValueType>::polytope_type const& overApproximation)
    : ParetoCurveCheckResult<ValueType>(points, underApproximation, overApproximation), state(state) {
    STORM_LOG_THROW(this->state.getNonZeroCount() == 1, storm::exceptions::InvalidOperationException,
                    "ParetoCheckResults are only relevant for a single state.");
}

template<typename ValueType>
SymbolicParetoCurveCheckResult<ValueType>::SymbolicParetoCurveCheckResult(storm::dd::Bdd const& state,
                                                                          std::vector<typename ParetoCurveCheckResult<ValueType>::ExtendedPointType>&& points,
                                                                          typename ParetoCurveCheckResult<ValueType>::polytope_type&& underApproximation,
                                                                          typename ParetoCurveCheckResult<ValueType>::polytope_type&& overApproximation)
    : ParetoCurveCheckResult<ValueType>(points, underApproximation, overApproximation), state(state) {
    STORM_LOG_THROW(this->state.getNonZeroCount() == 1, storm::exceptions::InvalidOperationException,
                    "ParetoCheckResults are only relevant for a single state.");
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicParetoCurveCheckResult<ValueType>::clone() const {
    return std::make_unique<SymbolicParetoCurveCheckResult<ValueType>>(this->state, this->points, this->underApproximation, this->overApproximation);
}

template<typename ValueType>
bool SymbolicParetoCurveCheckResult<ValueType>::isSymbolicParetoCurveCheckResult() const {
    return true;
}

template<typename ValueType>
bool SymbolicParetoCurveCheckResult<ValueType>::isSymbolic() const {
    return true;
}

template<typename ValueType>
void SymbolicParetoCurveCheckResult<ValueType>::filter(QualitativeCheckResult const& filter) {
    STORM_LOG_THROW(filter.isSymbolicQualitativeCheckResult(), storm::exceptions::InvalidOperationException,
                    "Cannot filter Symbolic check result with non-Symbolic filter.");
    STORM_LOG_THROW(filter.isResultForAllStates(), storm::exceptions::InvalidOperationException, "Cannot filter check result with non-complete filter.");
    SymbolicQualitativeCheckResult const& symbolicFilter = filter.asSymbolicQualitativeCheckResult();

    storm::dd::Bdd const& filterTruthValues = symbolicFilter.getTruthValuesVector();

    STORM_LOG_THROW(filterTruthValues.getNonZeroCount() == 1 && !(filterTruthValues && state).isZero(), storm::exceptions::InvalidOperationException,
                    "The check result fails to contain some results referred to by the filter.");
}

template<typename ValueType>
storm::dd::Bdd const& SymbolicParetoCurveCheckResult<ValueType>::getState() const {
    return state;
}

template class SymbolicParetoCurveCheckResult<double>;
template class SymbolicParetoCurveCheckResult<storm::RationalNumber>;
}  // namespace modelchecker
}  // namespace storm
