#include "storm/modelchecker/prctl/helper/SymbolicMdpPrctlHelper.h"

#include "storm/solver/SymbolicMinMaxLinearEquationSolver.h"

#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"

#include "storm/environment/Environment.h"

#include "storm/utility/constants.h"
#include "storm/utility/graph.h"

#include "storm/models/symbolic/StandardRewardModel.h"

#include "storm/modelchecker/results/SymbolicQualitativeCheckResult.h"
#include "storm/modelchecker/results/SymbolicQuantitativeCheckResult.h"

#include "storm/exceptions/InvalidArgumentException.h"
#include "storm/exceptions/InvalidPropertyException.h"
#include "storm/exceptions/UncheckedRequirementException.h"

namespace storm {
namespace modelchecker {
namespace helper {

enum class EquationSystemType { UntilProbabilities, ExpectedRewards };

template<typename ValueType>
storm::dd::Bdd computeValidSchedulerHint(EquationSystemType const& type, storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                         storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& maybeStates,
                                         storm::dd::Bdd const& targetStates) {
    storm::dd::Bdd result;

    if (type == EquationSystemType::UntilProbabilities) {
        result = storm::utility::graph::computeSchedulerProbGreater0E(model, transitionMatrix.notZero(), maybeStates, targetStates);
    } else if (type == EquationSystemType::ExpectedRewards) {
        result = storm::utility::graph::computeSchedulerProb1E(model, transitionMatrix.notZero(), maybeStates, targetStates, maybeStates || targetStates);
    }

    return result;
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicMdpPrctlHelper<ValueType>::computeUntilProbabilities(
    Environment const& env, OptimizationDirection dir, storm::models::symbolic::NondeterministicModel<ValueType> const& model,
    storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& maybeStates, storm::dd::Bdd const& statesWithProbability1,
    boost::optional<storm::dd::Add<ValueType>> const& startValues) {
    // Create the matrix and the vector for the equation system.
    storm::dd::Add<ValueType> maybeStatesAdd = maybeStates.template toAdd<ValueType>();

    // Start by cutting away all rows that do not belong to maybe states. Note that this leaves columns targeting
    // non-maybe states in the matrix.
    storm::dd::Add<ValueType> submatrix = transitionMatrix * maybeStatesAdd;

    // Then compute the vector that contains the one-step probabilities to a state with probability 1 for all
    // maybe states.
    storm::dd::Add<ValueType> prob1StatesAsColumn = statesWithProbability1.template toAdd<ValueType>();
    prob1StatesAsColumn = prob1StatesAsColumn.swapVariables(model.getRowColumnMetaVariablePairs());
    storm::dd::Add<ValueType> subvector = submatrix * prob1StatesAsColumn;
    subvector = subvector.sumAbstract(model.getColumnVariables());

    // Finally cut away all columns targeting non-maybe states.
    submatrix *= maybeStatesAdd.swapVariables(model.getRowColumnMetaVariablePairs());

    // Now solve the resulting equation system.
    storm::solver::GeneralSymbolicMinMaxLinearEquationSolverFactory<ValueType> linearEquationSolverFactory;
    std::unique_ptr<storm::solver::SymbolicMinMaxLinearEquationSolver<ValueType>> solver =
        linearEquationSolverFactory.create(submatrix, maybeStates, model.getIllegalMask() && maybeStates, model.getRowVariables(), model.getColumnVariables(),
                                           model.getNondeterminismVariables(), model.getRowColumnMetaVariablePairs());

    if (storm::solver::minimize(dir)) {
        solver->setHasUniqueSolution(true);
    }

    // Check requirements of solver.
    storm::solver::MinMaxLinearEquationSolverRequirements requirements = solver->getRequirements(env, dir);
    boost::optional<storm::dd::Bdd> initialScheduler;
    if (requirements.hasEnabledRequirement()) {
        if (requirements.validInitialScheduler()) {
            STORM_LOG_DEBUG("Computing valid scheduler, because the solver requires it.");
            initialScheduler = computeValidSchedulerHint(EquationSystemType::UntilProbabilities, model, transitionMatrix, maybeStates, statesWithProbability1);
            requirements.clearValidInitialScheduler();
        }
        requirements.clearBounds();
        if (requirements.uniqueSolution()) {
            // Check whether there are end components
            if (storm::utility::graph::performProb0E(model, transitionMatrix.notZero(), maybeStates, !maybeStates && model.getReachableStates()).isZero()) {
                requirements.clearUniqueSolution();
            }
        }
        STORM_LOG_THROW(!requirements.hasEnabledCriticalRequirement(), storm::exceptions::UncheckedRequirementException,
                        "Solver requirements " + requirements.getEnabledRequirementsAsString() + " not checked.");
    }
    if (initialScheduler) {
        solver->setInitialScheduler(initialScheduler.get());
    }
    solver->setBounds(storm::utility::zero<ValueType>(), storm::utility::one<ValueType>());
    solver->setRequirementsChecked();

    storm::dd::Add<ValueType> result =
        solver->solveEquations(env, dir, startValues ? startValues.get() : maybeStatesAdd.getDdManager().template getAddZero<ValueType>(), subvector);

    return std::unique_ptr<CheckResult>(new storm::modelchecker::SymbolicQuantitativeCheckResult<ValueType>(
        model.getReachableStates(), statesWithProbability1.template toAdd<ValueType>() + result));
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicMdpPrctlHelper<ValueType>::computeUntilProbabilities(
    Environment const& env, OptimizationDirection dir, storm::models::symbolic::NondeterministicModel<ValueType> const& model,
    storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& phiStates, storm::dd::Bdd const& psiStates, bool qualitative,
    boost::optional<storm::dd::Add<ValueType>> const& startValues) {
    // We need to identify the states which have to be taken out of the matrix, i.e. all states that have
    // probability 0 and 1 of satisfying the until-formula.
    std::pair<storm::dd::Bdd, storm::dd::Bdd> statesWithProbability01;
    if (dir == OptimizationDirection::Minimize) {
        statesWithProbability01 = storm::utility::graph::performProb01Min(model, phiStates, psiStates);
    } else {
        statesWithProbability01 = storm::utility::graph::performProb01Max(model, phiStates, psiStates);
    }

    storm::dd::Bdd maybeStates = !statesWithProbability01.first && !statesWithProbability01.second && model.getReachableStates();
    STORM_LOG_INFO("Preprocessing: " << statesWithProbability01.first.getNonZeroCount() << " states with probability 0, "
                                     << statesWithProbability01.second.getNonZeroCount() << " with probability 1 (" << maybeStates.getNonZeroCount()
                                     << " states remaining).");

    // Check whether we need to compute exact probabilities for some states.
    if (qualitative) {
        // Set the values for all maybe-states to 0.5 to indicate that their probability values are neither 0 nor 1.
        return std::unique_ptr<CheckResult>(new storm::modelchecker::SymbolicQuantitativeCheckResult<ValueType>(
            model.getReachableStates(),
            statesWithProbability01.second.template toAdd<ValueType>() +
                maybeStates.template toAdd<ValueType>() * model.getManager().getConstant(storm::utility::convertNumber<ValueType>(0.5))));
    } else {
        // If there are maybe states, we need to solve an equation system.
        if (!maybeStates.isZero()) {
            return computeUntilProbabilities(env, dir, model, transitionMatrix, maybeStates, statesWithProbability01.second,
                                             startValues ? maybeStates.ite(startValues.get(), model.getManager().template getAddZero<ValueType>())
                                                         : model.getManager().template getAddZero<ValueType>());
        } else {
            return std::unique_ptr<CheckResult>(new storm::modelchecker::SymbolicQuantitativeCheckResult<ValueType>(
                model.getReachableStates(), statesWithProbability01.second.template toAdd<ValueType>()));
        }
    }
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicMdpPrctlHelper<ValueType>::computeGloballyProbabilities(
    Environment const& env, OptimizationDirection dir, storm::models::symbolic::NondeterministicModel<ValueType> const& model,
    storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& psiStates, bool qualitative) {
    std::unique_ptr<CheckResult> result =
        computeUntilProbabilities(env, dir == OptimizationDirection::Minimize ? OptimizationDirection::Maximize : OptimizationDirection::Minimize, model,
                                  transitionMatrix, model.getReachableStates(), !psiStates && model.getReachableStates(), qualitative);
    result->asQuantitativeCheckResult<ValueType>().oneMinus();
    return result;
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicMdpPrctlHelper<ValueType>::computeNextProbabilities(Environment const& env, OptimizationDirection dir,
                                                                                         storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                                         storm::dd::Add<ValueType> const& transitionMatrix,
                                                                                         storm::dd::Bdd const& nextStates) {
    storm::dd::Add<ValueType> result = (transitionMatrix * nextStates.swapVariables(model.getRowColumnMetaVariablePairs()).template toAdd<ValueType>())
                                           .sumAbstract(model.getColumnVariables());
    if (dir == OptimizationDirection::Minimize) {
        result = (result + model.getIllegalMask().template toAdd<ValueType>()).minAbstract(model.getNondeterminismVariables());
    } else {
        result = result.maxAbstract(model.getNondeterminismVariables());
    }
    return std::unique_ptr<CheckResult>(new SymbolicQuantitativeCheckResult<ValueType>(model.getReachableStates(), result));
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicMdpPrctlHelper<ValueType>::computeBoundedUntilProbabilities(
    Environment const& env, OptimizationDirection dir, storm::models::symbolic::NondeterministicModel<ValueType> const& model,
    storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& phiStates, storm::dd::Bdd const& psiStates, uint_fast64_t stepBound) {
    // We need to identify the states which have to be taken out of the matrix, i.e. all states that have
    // probability 0 or 1 of satisfying the until-formula.
    storm::dd::Bdd statesWithProbabilityGreater0;
    if (dir == OptimizationDirection::Minimize) {
        statesWithProbabilityGreater0 = storm::utility::graph::performProbGreater0A(model, transitionMatrix.notZero(), phiStates, psiStates);
    } else {
        statesWithProbabilityGreater0 = storm::utility::graph::performProbGreater0E(model, transitionMatrix.notZero(), phiStates, psiStates);
    }
    storm::dd::Bdd maybeStates = statesWithProbabilityGreater0 && !psiStates && model.getReachableStates();

    // If there are maybe states, we need to perform matrix-vector multiplications.
    if (!maybeStates.isZero()) {
        // Create the matrix and the vector for the equation system.
        storm::dd::Add<ValueType> maybeStatesAdd = maybeStates.template toAdd<ValueType>();

        // Start by cutting away all rows that do not belong to maybe states. Note that this leaves columns targeting
        // non-maybe states in the matrix.
        storm::dd::Add<ValueType> submatrix = transitionMatrix * maybeStatesAdd;

        // Then compute the vector that contains the one-step probabilities to a state with probability 1 for all
        // maybe states.
        storm::dd::Add<ValueType> prob1StatesAsColumn = psiStates.template toAdd<ValueType>().swapVariables(model.getRowColumnMetaVariablePairs());
        storm::dd::Add<ValueType> subvector = (submatrix * prob1StatesAsColumn).sumAbstract(model.getColumnVariables());

        // Finally cut away all columns targeting non-maybe states.
        submatrix *= maybeStatesAdd.swapVariables(model.getRowColumnMetaVariablePairs());

        storm::solver::GeneralSymbolicMinMaxLinearEquationSolverFactory<ValueType> linearEquationSolverFactory;
        std::unique_ptr<storm::solver::SymbolicMinMaxLinearEquationSolver<ValueType>> solver =
            linearEquationSolverFactory.create(submatrix, maybeStates, model.getIllegalMask() && maybeStates, model.getRowVariables(),
                                               model.getColumnVariables(), model.getNondeterminismVariables(), model.getRowColumnMetaVariablePairs());
        storm::dd::Add<ValueType> result = solver->multiply(dir, model.getManager().template getAddZero<ValueType>(), &subvector, stepBound);

        return std::unique_ptr<CheckResult>(
            new storm::modelchecker::SymbolicQuantitativeCheckResult<ValueType>(model.getReachableStates(), psiStates.template toAdd<ValueType>() + result));
    } else {
        return std::unique_ptr<CheckResult>(
            new storm::modelchecker::SymbolicQuantitativeCheckResult<ValueType>(model.getReachableStates(), psiStates.template toAdd<ValueType>()));
    }
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicMdpPrctlHelper<ValueType>::computeInstantaneousRewards(
    Environment const& env, OptimizationDirection dir, storm::models::symbolic::NondeterministicModel<ValueType> const& model,
    storm::dd::Add<ValueType> const& transitionMatrix, RewardModelType const& rewardModel, uint_fast64_t stepBound) {
    // Only compute the result if the model has at least one reward this->getModel().
    STORM_LOG_THROW(rewardModel.hasStateRewards(), storm::exceptions::InvalidPropertyException,
                    "Computing instantaneous rewards for a reward model that does not define any state-rewards. The result is trivially 0.");

    // Perform the matrix-vector multiplication.
    storm::solver::GeneralSymbolicMinMaxLinearEquationSolverFactory<ValueType> linearEquationSolverFactory;
    std::unique_ptr<storm::solver::SymbolicMinMaxLinearEquationSolver<ValueType>> solver =
        linearEquationSolverFactory.create(transitionMatrix, model.getReachableStates(), model.getIllegalMask(), model.getRowVariables(),
                                           model.getColumnVariables(), model.getNondeterminismVariables(), model.getRowColumnMetaVariablePairs());
    storm::dd::Add<ValueType> result = solver->multiply(dir, rewardModel.getStateRewardVector(), nullptr, stepBound);

    return std::unique_ptr<CheckResult>(new SymbolicQuantitativeCheckResult<ValueType>(model.getReachableStates(), result));
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicMdpPrctlHelper<ValueType>::computeCumulativeRewards(Environment const& env, OptimizationDirection dir,
                                                                                         storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                                         storm::dd::Add<ValueType> const& transitionMatrix,
                                                                                         RewardModelType const& rewardModel, uint_fast64_t stepBound) {
    // Only compute the result if the model has at least one reward this->getModel().
    STORM_LOG_THROW(!rewardModel.empty(), storm::exceptions::InvalidPropertyException, "Reward model for formula is empty. Skipping formula.");

    // Compute the reward vector to add in each step based on the available reward models.
    storm::dd::Add<ValueType> totalRewardVector = rewardModel.getTotalRewardVector(transitionMatrix, model.getColumnVariables());

    // Perform the matrix-vector multiplication.
    storm::solver::GeneralSymbolicMinMaxLinearEquationSolverFactory<ValueType> linearEquationSolverFactory;
    std::unique_ptr<storm::solver::SymbolicMinMaxLinearEquationSolver<ValueType>> solver =
        linearEquationSolverFactory.create(model.getTransitionMatrix(), model.getReachableStates(), model.getIllegalMask(), model.getRowVariables(),
                                           model.getColumnVariables(), model.getNondeterminismVariables(), model.getRowColumnMetaVariablePairs());
    storm::dd::Add<ValueType> result = solver->multiply(dir, model.getManager().template getAddZero<ValueType>(), &totalRewardVector, stepBound);

    return std::unique_ptr<CheckResult>(new SymbolicQuantitativeCheckResult<ValueType>(model.getReachableStates(), result));
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicMdpPrctlHelper<ValueType>::computeReachabilityRewards(
    Environment const& env, OptimizationDirection dir, storm::models::symbolic::NondeterministicModel<ValueType> const& model,
    storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& transitionMatrixBdd, RewardModelType const& rewardModel,
    storm::dd::Bdd const& maybeStates, storm::dd::Bdd const& targetStates, storm::dd::Bdd const& infinityStates,
    boost::optional<storm::dd::Add<ValueType>> const& startValues) {
    // Create the matrix and the vector for the equation system.
    storm::dd::Add<ValueType> maybeStatesAdd = maybeStates.template toAdd<ValueType>();

    // Start by cutting away all rows that do not belong to maybe states. Note that this leaves columns targeting
    // non-maybe states in the matrix.
    storm::dd::Add<ValueType> submatrix = transitionMatrix * maybeStatesAdd;

    // Then compute the state reward vector to use in the computation.
    storm::dd::Add<ValueType> subvector = rewardModel.getTotalRewardVector(maybeStatesAdd, submatrix, model.getColumnVariables());

    // Since we are cutting away target and infinity states, we need to account for this by giving
    // choices the value infinity that have some successor contained in the infinity states.
    storm::dd::Bdd choicesWithInfinitySuccessor =
        (maybeStates && transitionMatrixBdd && infinityStates.swapVariables(model.getRowColumnMetaVariablePairs())).existsAbstract(model.getColumnVariables());
    subvector = choicesWithInfinitySuccessor.ite(model.getManager().template getInfinity<ValueType>(), subvector);

    // Finally cut away all columns targeting non-maybe states.
    submatrix *= maybeStatesAdd.swapVariables(model.getRowColumnMetaVariablePairs());

    // Now solve the resulting equation system.
    storm::solver::GeneralSymbolicMinMaxLinearEquationSolverFactory<ValueType> linearEquationSolverFactory;
    std::unique_ptr<storm::solver::SymbolicMinMaxLinearEquationSolver<ValueType>> solver =
        linearEquationSolverFactory.create(submatrix, maybeStates, model.getIllegalMask() && maybeStates, model.getRowVariables(), model.getColumnVariables(),
                                           model.getNondeterminismVariables(), model.getRowColumnMetaVariablePairs());

    if (storm::solver::maximize(dir)) {
        solver->setHasUniqueSolution(true);
    }

    // Check requirements of solver.
    storm::solver::MinMaxLinearEquationSolverRequirements requirements = solver->getRequirements(env, dir);
    boost::optional<storm::dd::Bdd> initialScheduler;
    if (requirements.hasEnabledRequirement()) {
        if (requirements.validInitialScheduler()) {
            STORM_LOG_DEBUG("Computing valid scheduler, because the solver requires it.");
            initialScheduler = computeValidSchedulerHint(EquationSystemType::ExpectedRewards, model, transitionMatrix, maybeStates, targetStates);
            requirements.clearValidInitialScheduler();
        }
        requirements.clearLowerBounds();
        if (requirements.uniqueSolution()) {
            // Check whether there are end components
            if (storm::utility::graph::performProb0E(model, transitionMatrixBdd, maybeStates, !maybeStates && model.getReachableStates()).isZero()) {
                requirements.clearUniqueSolution();
            }
        }
        STORM_LOG_THROW(!requirements.hasEnabledCriticalRequirement(), storm::exceptions::UncheckedRequirementException,
                        "Solver requirements " + requirements.getEnabledRequirementsAsString() + " not checked.");
    }
    if (initialScheduler) {
        solver->setInitialScheduler(initialScheduler.get());
    }
    solver->setLowerBound(storm::utility::zero<ValueType>());
    solver->setRequirementsChecked();

    storm::dd::Add<ValueType> result =
        solver->solveEquations(env, dir, startValues ? startValues.get() : maybeStatesAdd.getDdManager().template getAddZero<ValueType>(), subvector);

    return std::unique_ptr<CheckResult>(new storm::modelchecker::SymbolicQuantitativeCheckResult<ValueType>(
        model.getReachableStates(), infinityStates.ite(model.getManager().getConstant(storm::utility::infinity<ValueType>()), result)));
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicMdpPrctlHelper<ValueType>::computeReachabilityRewards(
    Environment const& env, OptimizationDirection dir, storm::models::symbolic::NondeterministicModel<ValueType> const& model,
    storm::dd::Add<ValueType> const& transitionMatrix, RewardModelType const& rewardModel, storm::dd::Bdd const& targetStates,
    boost::optional<storm::dd::Add<ValueType>> const& startValues) {
    // Only compute the result if there is at least one reward model.
    STORM_LOG_THROW(!rewardModel.empty(), storm::exceptions::InvalidPropertyException, "Missing reward model for formula. Skipping formula.");

    // Determine which states have a reward of infinity by definition.
    storm::dd::Bdd infinityStates;
    storm::dd::Bdd transitionMatrixBdd = transitionMatrix.notZero();
    if (dir == OptimizationDirection::Minimize) {
        infinityStates = storm::utility::graph::performProb1E(
            model, transitionMatrixBdd, model.getReachableStates(), targetStates,
            storm::utility::graph::performProbGreater0E(model, transitionMatrixBdd, model.getReachableStates(), targetStates));
    } else {
        infinityStates = storm::utility::graph::performProb1A(
            model, transitionMatrixBdd, targetStates,
            storm::utility::graph::performProbGreater0A(model, transitionMatrixBdd, model.getReachableStates(), targetStates));
    }
    infinityStates = !infinityStates && model.getReachableStates();

    storm::dd::Bdd maybeStates = (!targetStates && !infinityStates) && model.getReachableStates();

    STORM_LOG_INFO("Preprocessing: " << infinityStates.getNonZeroCount() << " states with reward infinity, " << targetStates.getNonZeroCount()
                                     << " target states (" << maybeStates.getNonZeroCount() << " states remaining).");

    // If there are maybe states, we need to solve an equation system.
    if (!maybeStates.isZero()) {
        return computeReachabilityRewards(env, dir, model, transitionMatrix, transitionMatrixBdd, rewardModel, maybeStates, targetStates, infinityStates,
                                          startValues ? maybeStates.ite(startValues.get(), model.getManager().template getAddZero<ValueType>())
                                                      : model.getManager().template getAddZero<ValueType>());
    } else {
        return std::unique_ptr<CheckResult>(new storm::modelchecker::SymbolicQuantitativeCheckResult<ValueType>(
            model.getReachableStates(),
            infinityStates.ite(model.getManager().getConstant(storm::utility::infinity<ValueType>()), model.getManager().template getAddZero<ValueType>())));
    }
}

template<typename ValueType>
std::unique_ptr<CheckResult> SymbolicMdpPrctlHelper<ValueType>::computeReachabilityTimes(Environment const& env, OptimizationDirection dir,
                                                                                         storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                                         storm::dd::Add<ValueType> const& transitionMatrix,
                                                                                         storm::dd::Bdd const& targetStates,
                                                                                         boost::optional<storm::dd::Add<ValueType>> const& startValues) {
    RewardModelType rewardModel(model.getManager().getConstant(storm::utility::one<ValueType>()), boost::none, boost::none);
    return computeReachabilityRewards(env, dir, model, transitionMatrix, rewardModel, targetStates, startValues);
}

template class SymbolicMdpPrctlHelper<double>;
template class SymbolicMdpPrctlHelper<storm::RationalNumber>;

}  // namespace helper
}  // namespace modelchecker
}  // namespace storm
