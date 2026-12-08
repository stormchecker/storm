#pragma once

#include <optional>

#include <memory>

#include "storm/models/symbolic/MarkovAutomaton.h"

#include "storm/modelchecker/results/CheckResult.h"

#include "storm/solver/OptimizationDirection.h"
#include "storm/utility/NumberTraits.h"

namespace storm {

class Environment;

namespace modelchecker {
namespace helper {

class HybridMarkovAutomatonCslHelper {
   public:
    template<typename ValueType>
    static std::unique_ptr<CheckResult> computeReachabilityRewards(Environment const& env, OptimizationDirection dir,
                                                                   storm::models::symbolic::MarkovAutomaton<ValueType> const& model,
                                                                   storm::dd::Add<ValueType> const& transitionMatrix, storm::dd::Bdd const& markovianStates,
                                                                   storm::dd::Add<ValueType> const& exitRateVector,
                                                                   typename storm::models::symbolic::Model<ValueType>::RewardModelType const& rewardModel,
                                                                   storm::dd::Bdd const& targetStates, bool qualitative);

    template<typename ValueType, typename std::enable_if<storm::NumberTraits<ValueType>::SupportsExponential, int>::type = 0>
    static std::unique_ptr<CheckResult> computeBoundedUntilProbabilities(Environment const& env, OptimizationDirection dir,
                                                                         storm::models::symbolic::MarkovAutomaton<ValueType> const& model,
                                                                         storm::dd::Add<ValueType> const& transitionMatrix,
                                                                         storm::dd::Bdd const& markovianStates, storm::dd::Add<ValueType> const& exitRateVector,
                                                                         storm::dd::Bdd const& phiStates, storm::dd::Bdd const& psiStates, bool qualitative,
                                                                         double lowerBound, std::optional<double> const& upperBound);

    template<typename ValueType, typename std::enable_if<!storm::NumberTraits<ValueType>::SupportsExponential, int>::type = 0>
    static std::unique_ptr<CheckResult> computeBoundedUntilProbabilities(Environment const& env, OptimizationDirection dir,
                                                                         storm::models::symbolic::MarkovAutomaton<ValueType> const& model,
                                                                         storm::dd::Add<ValueType> const& transitionMatrix,
                                                                         storm::dd::Bdd const& markovianStates, storm::dd::Add<ValueType> const& exitRateVector,
                                                                         storm::dd::Bdd const& phiStates, storm::dd::Bdd const& psiStates, bool qualitative,
                                                                         double lowerBound, std::optional<double> const& upperBound);
};

}  // namespace helper
}  // namespace modelchecker
}  // namespace storm
