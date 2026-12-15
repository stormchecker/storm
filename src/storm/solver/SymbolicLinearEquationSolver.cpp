#include "storm/solver/SymbolicLinearEquationSolver.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/DdManager.h"
#include "storm/environment/solver/SolverEnvironment.h"
#include "storm/exceptions/InvalidEnvironmentException.h"
#include "storm/solver/SolverSelectionOptions.h"
#include "storm/solver/SymbolicEliminationLinearEquationSolver.h"
#include "storm/solver/SymbolicNativeLinearEquationSolver.h"
#include "storm/utility/macros.h"

namespace storm {
namespace solver {

template<typename ValueType>
SymbolicLinearEquationSolver<ValueType>::SymbolicLinearEquationSolver() {
    // Intentionally left empty.
}

template<typename ValueType>
SymbolicLinearEquationSolver<ValueType>::SymbolicLinearEquationSolver(
    storm::dd::Add<ValueType> const& A, storm::dd::Bdd const& allRows, std::set<storm::expressions::Variable> const& rowMetaVariables,
    std::set<storm::expressions::Variable> const& columnMetaVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs)
    : SymbolicLinearEquationSolver(allRows, rowMetaVariables, columnMetaVariables, rowColumnMetaVariablePairs) {
    this->setMatrix(A);
}

template<typename ValueType>
SymbolicLinearEquationSolver<ValueType>::SymbolicLinearEquationSolver(
    storm::dd::Bdd const& allRows, std::set<storm::expressions::Variable> const& rowMetaVariables,
    std::set<storm::expressions::Variable> const& columnMetaVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs)
    : SymbolicEquationSolver<ValueType>(allRows),
      rowMetaVariables(rowMetaVariables),
      columnMetaVariables(columnMetaVariables),
      rowColumnMetaVariablePairs(rowColumnMetaVariablePairs) {
    // Intentionally left empty.
}

template<typename ValueType>
storm::dd::Add<ValueType> SymbolicLinearEquationSolver<ValueType>::multiply(storm::dd::Add<ValueType> const& x, storm::dd::Add<ValueType> const* b,
                                                                            uint_fast64_t n) const {
    storm::dd::Add<ValueType> xCopy = x;

    // Perform matrix-vector multiplication while the bound is met.
    for (uint_fast64_t i = 0; i < n; ++i) {
        xCopy = xCopy.swapVariables(this->rowColumnMetaVariablePairs);
        xCopy = this->A.multiplyMatrix(xCopy, this->columnMetaVariables);
        if (b != nullptr) {
            xCopy += *b;
        }
    }

    return xCopy;
}

template<typename ValueType>
LinearEquationSolverProblemFormat SymbolicLinearEquationSolver<ValueType>::getEquationProblemFormat(Environment const& env) const {
    return LinearEquationSolverProblemFormat::EquationSystem;
}

template<typename ValueType>
LinearEquationSolverRequirements SymbolicLinearEquationSolver<ValueType>::getRequirements(Environment const& env) const {
    // Return empty requirements by default.
    return LinearEquationSolverRequirements();
}

template<typename ValueType>
void SymbolicLinearEquationSolver<ValueType>::setMatrix(storm::dd::Add<ValueType> const& newA) {
    this->A = newA;
}

template<typename ValueType>
void SymbolicLinearEquationSolver<ValueType>::setData(
    storm::dd::Bdd const& allRows, std::set<storm::expressions::Variable> const& rowMetaVariables,
    std::set<storm::expressions::Variable> const& columnMetaVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs) {
    this->setAllRows(allRows);
    this->rowMetaVariables = rowMetaVariables;
    this->columnMetaVariables = columnMetaVariables;
    this->rowColumnMetaVariablePairs = rowColumnMetaVariablePairs;
}

template<typename ValueType>
std::unique_ptr<storm::solver::SymbolicLinearEquationSolver<ValueType>> SymbolicLinearEquationSolverFactory<ValueType>::create(
    Environment const& env, storm::dd::Add<ValueType> const& A, storm::dd::Bdd const& allRows, std::set<storm::expressions::Variable> const& rowMetaVariables,
    std::set<storm::expressions::Variable> const& columnMetaVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs) const {
    std::unique_ptr<storm::solver::SymbolicLinearEquationSolver<ValueType>> solver =
        this->create(env, allRows, rowMetaVariables, columnMetaVariables, rowColumnMetaVariablePairs);
    solver->setMatrix(A);
    return solver;
}

template<typename ValueType>
std::unique_ptr<storm::solver::SymbolicLinearEquationSolver<ValueType>> SymbolicLinearEquationSolverFactory<ValueType>::create(
    Environment const& env, storm::dd::Bdd const& allRows, std::set<storm::expressions::Variable> const& rowMetaVariables,
    std::set<storm::expressions::Variable> const& columnMetaVariables,
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs) const {
    std::unique_ptr<storm::solver::SymbolicLinearEquationSolver<ValueType>> solver = this->create(env);
    solver->setData(allRows, rowMetaVariables, columnMetaVariables, rowColumnMetaVariablePairs);
    return solver;
}

template<typename ValueType>
LinearEquationSolverProblemFormat SymbolicLinearEquationSolverFactory<ValueType>::getEquationProblemFormat(Environment const& env) const {
    return this->create(env)->getEquationProblemFormat(env);
}

template<typename ValueType>
LinearEquationSolverRequirements SymbolicLinearEquationSolverFactory<ValueType>::getRequirements(Environment const& env) const {
    return this->create(env)->getRequirements(env);
}

template<>
std::unique_ptr<storm::solver::SymbolicLinearEquationSolver<storm::RationalFunction>>
GeneralSymbolicLinearEquationSolverFactory<storm::RationalFunction>::create(Environment const& env) const {
    EquationSolverType type = env.solver().getLinearEquationSolverType();

    // Adjust the solver type if it is not supported in the Dd engine with rational functions
    if (type != EquationSolverType::Elimination) {
        type = EquationSolverType::Elimination;
        STORM_LOG_INFO("The selected equation solver is not available in the parametric dd engine. Falling back to " << toString(type) << " solver.");
    }

    switch (type) {
        case EquationSolverType::Elimination:
            return std::make_unique<SymbolicEliminationLinearEquationSolver<storm::RationalFunction>>();
        default:
            STORM_LOG_THROW(false, storm::exceptions::InvalidEnvironmentException, "Unknown solver type.");
            return nullptr;
    }
}

template<typename ValueType>
std::unique_ptr<storm::solver::SymbolicLinearEquationSolver<ValueType>> GeneralSymbolicLinearEquationSolverFactory<ValueType>::create(
    Environment const& env) const {
    EquationSolverType type = env.solver().getLinearEquationSolverType();

    // Adjust the solver type if it is not supported in the Dd engine
    if (type != EquationSolverType::Native && type != EquationSolverType::Elimination) {
        type = EquationSolverType::Native;
        STORM_LOG_INFO("The selected equation solver is not available in the dd engine. Falling back to " << toString(type) << " solver.");
    }

    switch (type) {
        case EquationSolverType::Native:
            return std::make_unique<SymbolicNativeLinearEquationSolver<ValueType>>();
        case EquationSolverType::Elimination:
            return std::make_unique<SymbolicEliminationLinearEquationSolver<ValueType>>();
        default:
            STORM_LOG_THROW(false, storm::exceptions::InvalidEnvironmentException, "Unknown solver type.");
            return nullptr;
    }
}

template class SymbolicLinearEquationSolver<double>;
template class SymbolicLinearEquationSolverFactory<double>;
template class GeneralSymbolicLinearEquationSolverFactory<double>;
template class SymbolicLinearEquationSolver<storm::RationalNumber>;
template class SymbolicLinearEquationSolverFactory<storm::RationalNumber>;
template class GeneralSymbolicLinearEquationSolverFactory<storm::RationalNumber>;
template class SymbolicLinearEquationSolver<storm::RationalFunction>;
template class SymbolicLinearEquationSolverFactory<storm::RationalFunction>;
template class GeneralSymbolicLinearEquationSolverFactory<storm::RationalFunction>;
}  // namespace solver
}  // namespace storm
