#pragma once

#include <optional>

#include <memory>

#include "storm/models/symbolic/Ctmc.h"

#include "storm/modelchecker/results/CheckResult.h"

#include "storm/solver/LinearEquationSolver.h"

#include "storm/utility/NumberTraits.h"

namespace storm {

class Environment;

namespace modelchecker::helper {

class HybridCtmcCslHelper {
   public:
    template<typename ValueType>
        requires storm::NumberTraits<ValueType>::SupportsExponential
    static std::unique_ptr<CheckResult> computeBoundedUntilProbabilities(Environment const& env, storm::models::symbolic::Ctmc<ValueType> const& model,
                                                                         bool onlyInitialStatesRelevant, storm::dd::Add<ValueType> const& rateMatrix,
                                                                         storm::dd::Add<ValueType> const& exitRateVector, storm::dd::Bdd const& phiStates,
                                                                         storm::dd::Bdd const& psiStates, bool qualitative, ValueType lowerBound,
                                                                         std::optional<ValueType> const& upperBound);

    template<typename ValueType>
        requires storm::NumberTraits<ValueType>::SupportsExponential
    static std::unique_ptr<CheckResult> computeInstantaneousRewards(Environment const& env, storm::models::symbolic::Ctmc<ValueType> const& model,
                                                                    bool onlyInitialStatesRelevant, storm::dd::Add<ValueType> const& rateMatrix,
                                                                    storm::dd::Add<ValueType> const& exitRateVector,
                                                                    typename storm::models::symbolic::Model<ValueType>::RewardModelType const& rewardModel,
                                                                    ValueType timeBound);

    template<typename ValueType>
        requires storm::NumberTraits<ValueType>::SupportsExponential
    static std::unique_ptr<CheckResult> computeCumulativeRewards(Environment const& env, storm::models::symbolic::Ctmc<ValueType> const& model,
                                                                 bool onlyInitialStatesRelevant, storm::dd::Add<ValueType> const& rateMatrix,
                                                                 storm::dd::Add<ValueType> const& exitRateVector,
                                                                 typename storm::models::symbolic::Model<ValueType>::RewardModelType const& rewardModel,
                                                                 ValueType timeBound);

    template<typename ValueType>
    static std::unique_ptr<CheckResult> computeUntilProbabilities(Environment const& env, storm::models::symbolic::Ctmc<ValueType> const& model,
                                                                  storm::dd::Add<ValueType> const& rateMatrix, storm::dd::Add<ValueType> const& exitRateVector,
                                                                  storm::dd::Bdd const& phiStates, storm::dd::Bdd const& psiStates, bool qualitative);

    template<typename ValueType>
    static std::unique_ptr<CheckResult> computeReachabilityRewards(Environment const& env, storm::models::symbolic::Ctmc<ValueType> const& model,
                                                                   storm::dd::Add<ValueType> const& rateMatrix, storm::dd::Add<ValueType> const& exitRateVector,
                                                                   typename storm::models::symbolic::Model<ValueType>::RewardModelType const& rewardModel,
                                                                   storm::dd::Bdd const& targetStates, bool qualitative);

    template<typename ValueType>
    static std::unique_ptr<CheckResult> computeNextProbabilities(Environment const& env, storm::models::symbolic::Ctmc<ValueType> const& model,
                                                                 storm::dd::Add<ValueType> const& rateMatrix, storm::dd::Add<ValueType> const& exitRateVector,
                                                                 storm::dd::Bdd const& nextStates);

    /*!
     * Converts the given rate-matrix into a time-abstract probability matrix.
     *
     * @param model The symbolic model.
     * @param rateMatrix The rate matrix.
     * @param exitRateVector The exit rate vector of the model.
     * @return The probability matrix.
     */
    template<typename ValueType>
    static storm::dd::Add<ValueType> computeProbabilityMatrix(storm::dd::Add<ValueType> const& rateMatrix, storm::dd::Add<ValueType> const& exitRateVector);

    /*!
     * Computes the matrix representing the transitions of the uniformized CTMC.
     *
     * @param transitionMatrix The matrix to uniformize.
     * @param exitRateVector The exit rate vector.
     * @param maybeStates The states that need to be considered.
     * @param uniformizationRate The rate to be used for uniformization.
     * @return The uniformized matrix.
     */
    template<typename ValueType>
    static storm::dd::Add<ValueType> computeUniformizedMatrix(storm::models::symbolic::Ctmc<ValueType> const& model,
                                                              storm::dd::Add<ValueType> const& transitionMatrix,
                                                              storm::dd::Add<ValueType> const& exitRateVector, storm::dd::Bdd const& maybeStates,
                                                              ValueType uniformizationRate);
};

}  // namespace modelchecker::helper
}  // namespace storm
