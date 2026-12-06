#include "storm/solver/SymbolicEquationSolver.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/exceptions/UnmetRequirementException.h"
#include "storm/utility/macros.h"

namespace storm {
namespace solver {

template<typename ValueType>
SymbolicEquationSolver<ValueType>::SymbolicEquationSolver(storm::dd::Bdd const& allRows) : allRows(allRows) {
    // Intentionally left empty.
}

template<typename ValueType>
storm::dd::DdManager& SymbolicEquationSolver<ValueType>::getDdManager() const {
    return this->allRows.getDdManager();
}

template<typename ValueType>
void SymbolicEquationSolver<ValueType>::setAllRows(storm::dd::Bdd const& allRows) {
    this->allRows = allRows;
}

template<typename ValueType>
storm::dd::Bdd const& SymbolicEquationSolver<ValueType>::getAllRows() const {
    return this->allRows;
}

template<typename ValueType>
void SymbolicEquationSolver<ValueType>::setLowerBounds(storm::dd::Add<ValueType> const& lowerBounds) {
    this->lowerBounds = lowerBounds;
}

template<typename ValueType>
void SymbolicEquationSolver<ValueType>::setLowerBound(ValueType const& lowerBound) {
    this->lowerBound = lowerBound;
}

template<typename ValueType>
void SymbolicEquationSolver<ValueType>::setUpperBounds(storm::dd::Add<ValueType> const& upperBounds) {
    this->upperBounds = upperBounds;
}

template<typename ValueType>
void SymbolicEquationSolver<ValueType>::setUpperBound(ValueType const& upperBound) {
    this->upperBound = upperBound;
}

template<typename ValueType>
void SymbolicEquationSolver<ValueType>::setBounds(ValueType const& lowerBound, ValueType const& upperBound) {
    setLowerBound(lowerBound);
    setUpperBound(upperBound);
}

template<typename ValueType>
void SymbolicEquationSolver<ValueType>::setBounds(storm::dd::Add<ValueType> const& lowerBounds, storm::dd::Add<ValueType> const& upperBounds) {
    setLowerBounds(lowerBounds);
    setUpperBounds(upperBounds);
}

template<typename ValueType>
bool SymbolicEquationSolver<ValueType>::hasLowerBound() const {
    return static_cast<bool>(lowerBound);
}

template<typename ValueType>
ValueType const& SymbolicEquationSolver<ValueType>::getLowerBound() const {
    return lowerBound.get();
}

template<typename ValueType>
bool SymbolicEquationSolver<ValueType>::hasLowerBounds() const {
    return static_cast<bool>(lowerBounds);
}

template<typename ValueType>
storm::dd::Add<ValueType> const& SymbolicEquationSolver<ValueType>::getLowerBounds() const {
    return lowerBounds.get();
}

template<typename ValueType>
bool SymbolicEquationSolver<ValueType>::hasUpperBound() const {
    return static_cast<bool>(upperBound);
}

template<typename ValueType>
ValueType const& SymbolicEquationSolver<ValueType>::getUpperBound() const {
    return upperBound.get();
}

template<typename ValueType>
bool SymbolicEquationSolver<ValueType>::hasUpperBounds() const {
    return static_cast<bool>(upperBounds);
}

template<typename ValueType>
storm::dd::Add<ValueType> const& SymbolicEquationSolver<ValueType>::getUpperBounds() const {
    return upperBounds.get();
}

template<typename ValueType>
storm::dd::Add<ValueType> SymbolicEquationSolver<ValueType>::getLowerBoundsVector() const {
    STORM_LOG_THROW(lowerBound || lowerBounds, storm::exceptions::UnmetRequirementException, "Requiring lower bounds, but did not get any.");
    if (lowerBounds) {
        return lowerBounds.get();
    } else {
        return this->allRows.ite(this->allRows.getDdManager().getConstant(lowerBound.get()), this->allRows.getDdManager().template getAddZero<ValueType>());
    }
}

template<typename ValueType>
storm::dd::Add<ValueType> SymbolicEquationSolver<ValueType>::getUpperBoundsVector() const {
    STORM_LOG_THROW(upperBound || upperBounds, storm::exceptions::UnmetRequirementException, "Requiring upper bounds, but did not get any.");
    if (upperBounds) {
        return upperBounds.get();
    } else {
        return this->allRows.ite(this->allRows.getDdManager().getConstant(upperBound.get()), this->allRows.getDdManager().template getAddZero<ValueType>());
    }
}

template class SymbolicEquationSolver<double>;
template class SymbolicEquationSolver<storm::RationalNumber>;
template class SymbolicEquationSolver<storm::RationalFunction>;
}  // namespace solver
}  // namespace storm
