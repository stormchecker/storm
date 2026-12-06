#pragma once

#include "storm/models/symbolic/Model.h"

#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"

#include "storm/solver/LinearEquationSolver.h"

namespace storm {

class Environment;

namespace modelchecker {
// Forward-declare result class.
class CheckResult;

namespace helper {

template<typename ValueType>
class HybridDtmcPrctlHelper {
   public:
    typedef typename storm::models::symbolic::Model<ValueType>::RewardModelType RewardModelType;

    static std::unique_ptr<CheckResult> computeBoundedUntilProbabilities(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                         storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& phiStates,
                                                                         storm::dd::Bdd const& psiStates, uint_fast64_t stepBound);

    static std::unique_ptr<CheckResult> computeNextProbabilities(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                 storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& nextStates);

    static std::unique_ptr<CheckResult> computeUntilProbabilities(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                  storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& phiStates,
                                                                  storm::dd::Bdd const& psiStates, bool qualitative);

    static std::unique_ptr<CheckResult> computeGloballyProbabilities(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                     storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& psiStates,
                                                                     bool qualitative);

    static std::unique_ptr<CheckResult> computeCumulativeRewards(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                 storm::dd::Add<ValueType> const& transitionMatrix, RewardModelType const& rewardModel,
                                                                 uint_fast64_t stepBound);

    static std::unique_ptr<CheckResult> computeInstantaneousRewards(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                    storm::dd::Add<ValueType> const& transitionMatrix, RewardModelType const& rewardModel,
                                                                    uint_fast64_t stepBound);

    static std::unique_ptr<CheckResult> computeReachabilityRewards(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                   storm::dd::Add<ValueType> const& transitionMatrix, RewardModelType const& rewardModel,
                                                                   storm::dd::Bdd const& targetStates, bool qualitative);

    static std::unique_ptr<CheckResult> computeReachabilityTimes(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                 storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& targetStates,
                                                                 bool qualitative);
};

}  // namespace helper
}  // namespace modelchecker
}  // namespace storm
