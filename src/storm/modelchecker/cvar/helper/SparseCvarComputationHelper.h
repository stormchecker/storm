#pragma once

#include "storm/environment/Environment.h"
#include "storm/environment/modelchecker/CvarModelCheckerEnvironment.h"
#include "storm/environment/modelchecker/ModelCheckerEnvironment.h"
#include "storm/exceptions/InvalidPropertyException.h"
#include "storm/exceptions/NotImplementedException.h"
#include "storm/exceptions/UnexpectedException.h"
#include "storm/modelchecker/cvar/CvarClassification.h"
#include "storm/modelchecker/cvar/CvarComputationResult.h"
#include "storm/modelchecker/cvar/CvarQueryInformation.h"
#include "storm/modelchecker/cvar/helper/SparseSspCvarParetoViHelper.h"
#include "storm/modelchecker/cvar/helper/SparseSspRewardCvarParetoViHelper.h"
#include "storm/modelchecker/cvar/helper/SparseWeightedReachabilityCvarLpHelper.h"
#include "storm/modelchecker/cvar/preprocessing/SspCvarPreprocessor.h"
#include "storm/modelchecker/cvar/preprocessing/WeightedReachabilityCvarPreprocessor.h"
#include "storm/storage/BitVector.h"

namespace storm {
namespace modelchecker {
namespace cvar {

template<typename SparseMdpModelType>
class SparseCvarComputationHelper {
   public:
    using ValueType = typename SparseMdpModelType::ValueType;

    SparseCvarComputationHelper(SparseMdpModelType const& model, CvarQueryInformation const& queryInformation, storm::storage::BitVector const& targetStates)
        : model(model), queryInformation(queryInformation), targetStates(targetStates) {
        // Intentionally left empty.
    }

    CvarComputationResult<ValueType> computeCvar(Environment const& env, bool produceScheduler = false) const {
        auto backendKind = selectCvarBackend(model, queryInformation, targetStates, env.modelchecker().cvar().getMethod());

        switch (backendKind) {
            case CvarBackendKind::WeightedReachability: {
                auto weightedReachabilityPreprocessingResult =
                    preprocessing::preprocessWeightedReachabilityCvar(model, queryInformation, targetStates, produceScheduler);
                SparseWeightedReachabilityCvarLpHelper<ValueType> cvarHelper(queryInformation, weightedReachabilityPreprocessingResult);
                return cvarHelper.computeCvar(env, produceScheduler);
            }
            case CvarBackendKind::Ssp: {
                if (queryInformation.optimizationDirection == storm::solver::OptimizationDirection::Minimize &&
                    queryInformation.interpretation == CvarInterpretation::Cost) {
                    return computeSspCvar<SparseSspCvarParetoViHelper<ValueType>>(
                        env, preprocessing::preprocessSspCvar(env, model, queryInformation, targetStates), produceScheduler);
                }
                if (queryInformation.optimizationDirection == storm::solver::OptimizationDirection::Maximize &&
                    queryInformation.interpretation == CvarInterpretation::Reward) {
                    return computeSspCvar<SparseSspRewardCvarParetoViHelper<ValueType>>(
                        env, preprocessing::preprocessSspRewardCvar(env, model, queryInformation, targetStates), produceScheduler);
                }
                STORM_LOG_THROW(false, storm::exceptions::InvalidPropertyException,
                                "CVaR SSP value iteration currently supports only minimizing costs and maximizing rewards.");
            }
        }
        STORM_LOG_THROW(false, storm::exceptions::UnexpectedException, "Encountered an unknown CVaR backend.");
    }

   private:
    template<typename SspHelper>
    CvarComputationResult<ValueType> computeSspCvar(Environment const& env, preprocessing::SspCvarPreprocessingResult<ValueType> const& preprocessingResult,
                                                    bool produceScheduler) const {
        if (!produceScheduler && preprocessingResult.targetStates.get(preprocessingResult.initialState)) {
            return {storm::utility::zero<ValueType>(), nullptr};
        }
        SspHelper helper(queryInformation, preprocessingResult);
        auto result = helper.computeCvar(env, produceScheduler);
        result.value -= preprocessingResult.initialPrefixWeight;
        return result;
    }

    SparseMdpModelType const& model;
    CvarQueryInformation const& queryInformation;
    storm::storage::BitVector const& targetStates;
};

}  // namespace cvar
}  // namespace modelchecker
}  // namespace storm
