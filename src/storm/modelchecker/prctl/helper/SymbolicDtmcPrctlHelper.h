#pragma once

#include "storm/models/symbolic/Model.h"

#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"

#include "storm/solver/SymbolicLinearEquationSolver.h"

namespace storm {

class Environment;

namespace modelchecker {
namespace helper {

template<typename ValueType>
class SymbolicDtmcPrctlHelper {
   public:
    typedef typename storm::models::symbolic::Model<ValueType>::RewardModelType RewardModelType;

    static storm::dd::Add<ValueType> computeBoundedUntilProbabilities(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                      storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& phiStates,
                                                                      storm::dd::Bdd const& psiStates, uint_fast64_t stepBound);

    static storm::dd::Add<ValueType> computeNextProbabilities(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                              storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& nextStates);

    static storm::dd::Add<ValueType> computeUntilProbabilities(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                               storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& phiStates,
                                                               storm::dd::Bdd const& psiStates, bool qualitative,
                                                               boost::optional<storm::dd::Add<ValueType>> const& startValues = boost::none);

    static storm::dd::Add<ValueType> computeUntilProbabilities(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                               storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& maybeStates,
                                                               storm::dd::Bdd const& statesWithProbability1,
                                                               boost::optional<storm::dd::Add<ValueType>> const& startValues = boost::none);

    static storm::dd::Add<ValueType> computeGloballyProbabilities(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                  storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& psiStates,
                                                                  bool qualitative);

    static storm::dd::Add<ValueType> computeCumulativeRewards(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                              storm::dd::Add<ValueType> const& transitionMatrix, RewardModelType const& rewardModel,
                                                              uint_fast64_t stepBound);

    static storm::dd::Add<ValueType> computeInstantaneousRewards(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                 storm::dd::Add<ValueType> const& transitionMatrix, RewardModelType const& rewardModel,
                                                                 uint_fast64_t stepBound);

    static storm::dd::Add<ValueType> computeReachabilityRewards(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                storm::dd::Add<ValueType> const& transitionMatrix, RewardModelType const& rewardModel,
                                                                storm::dd::Bdd const& targetStates, bool qualitative,
                                                                boost::optional<storm::dd::Add<ValueType>> const& startValues = boost::none);

    static storm::dd::Add<ValueType> computeReachabilityRewards(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                                storm::dd::Add<ValueType> const& transitionMatrix, RewardModelType const& rewardModel,
                                                                storm::dd::Bdd const& maybeStates, storm::dd::Bdd const& targetStates,
                                                                storm::dd::Bdd const& infinityStates,
                                                                boost::optional<storm::dd::Add<ValueType>> const& startValues = boost::none);

    static storm::dd::Add<ValueType> computeReachabilityTimes(Environment const& env, storm::models::symbolic::Model<ValueType> const& model,
                                                              storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& targetStates,
                                                              bool qualitative, boost::optional<storm::dd::Add<ValueType>> const& startValues = boost::none);
};

}  // namespace helper
}  // namespace modelchecker
}  // namespace storm
