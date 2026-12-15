#pragma once

#include "storm/models/symbolic/NondeterministicModel.h"

#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"

#include "storm/solver/SolveGoal.h"
#include "storm/solver/SymbolicMinMaxLinearEquationSolver.h"

namespace storm {

class Environment;

namespace modelchecker {
// Forward-declare result class.
class CheckResult;

namespace helper {

template<typename ValueType>
class SymbolicMdpPrctlHelper {
   public:
    typedef typename storm::models::symbolic::NondeterministicModel<ValueType>::RewardModelType RewardModelType;

    static std::unique_ptr<CheckResult> computeBoundedUntilProbabilities(Environment const& env, OptimizationDirection dir,
                                                                         storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                         storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& phiStates,
                                                                         storm::dd::Bdd const& psiStates, uint_fast64_t stepBound);

    static std::unique_ptr<CheckResult> computeNextProbabilities(Environment const& env, OptimizationDirection dir,
                                                                 storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                 storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& nextStates);

    static std::unique_ptr<CheckResult> computeUntilProbabilities(Environment const& env, OptimizationDirection dir,
                                                                  storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                  storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& phiStates,
                                                                  storm::dd::Bdd const& psiStates, bool qualitative,
                                                                  boost::optional<storm::dd::Add<ValueType>> const& startValues = boost::none);

    static std::unique_ptr<CheckResult> computeUntilProbabilities(Environment const& env, OptimizationDirection dir,
                                                                  storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                  storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& maybeStates,
                                                                  storm::dd::Bdd const& statesWithProbability1,
                                                                  boost::optional<storm::dd::Add<ValueType>> const& startValues = boost::none);

    static std::unique_ptr<CheckResult> computeGloballyProbabilities(Environment const& env, OptimizationDirection dir,
                                                                     storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                     storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& psiStates,
                                                                     bool qualitative);

    static std::unique_ptr<CheckResult> computeCumulativeRewards(Environment const& env, OptimizationDirection dir,
                                                                 storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                 storm::dd::Add<ValueType> const& transitionMatrix, RewardModelType const& rewardModel,
                                                                 uint_fast64_t stepBound);

    static std::unique_ptr<CheckResult> computeInstantaneousRewards(Environment const& env, OptimizationDirection dir,
                                                                    storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                    storm::dd::Add<ValueType> const& transitionMatrix, RewardModelType const& rewardModel,
                                                                    uint_fast64_t stepBound);

    static std::unique_ptr<CheckResult> computeReachabilityRewards(Environment const& env, OptimizationDirection dir,
                                                                   storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                   storm::dd::Add<ValueType> const& transitionMatrix, RewardModelType const& rewardModel,
                                                                   storm::dd::Bdd const& targetStates,
                                                                   boost::optional<storm::dd::Add<ValueType>> const& startValues = boost::none);

    static std::unique_ptr<CheckResult> computeReachabilityRewards(Environment const& env, OptimizationDirection dir,
                                                                   storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                   storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& transitionMatrixBdd,
                                                                   RewardModelType const& rewardModel, storm::dd::Bdd const& maybeStates,
                                                                   storm::dd::Bdd const& targetStates, storm::dd::Bdd const& infinityStates,
                                                                   boost::optional<storm::dd::Add<ValueType>> const& startValues = boost::none);

    static std::unique_ptr<CheckResult> computeReachabilityTimes(Environment const& env, OptimizationDirection dir,
                                                                 storm::models::symbolic::NondeterministicModel<ValueType> const& model,
                                                                 storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& targetStates,
                                                                 boost::optional<storm::dd::Add<ValueType>> const& startValues = boost::none);
};

}  // namespace helper
}  // namespace modelchecker
}  // namespace storm
