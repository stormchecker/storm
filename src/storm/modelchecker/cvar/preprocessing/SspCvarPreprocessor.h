#pragma once

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

#include "storm/environment/Environment.h"
#include "storm/environment/modelchecker/CvarModelCheckerEnvironment.h"
#include "storm/environment/modelchecker/ModelCheckerEnvironment.h"
#include "storm/exceptions/InvalidPropertyException.h"
#include "storm/exceptions/NotImplementedException.h"
#include "storm/exceptions/UnexpectedException.h"
#include "storm/modelchecker/cvar/CvarQueryInformation.h"
#include "storm/modelchecker/cvar/ZeroWeightTransformation.h"
#include "storm/modelchecker/cvar/preprocessing/SspCvarPreprocessingResult.h"
#include "storm/modelchecker/prctl/helper/SparseMdpPrctlHelper.h"
#include "storm/models/sparse/StandardRewardModel.h"
#include "storm/solver/SolveGoal.h"
#include "storm/storage/BitVector.h"
#include "storm/storage/SparseMatrix.h"
#include "storm/transformer/zeroWeight/GlobalZeroWeightActionTransformer.h"
#include "storm/transformer/zeroWeight/LocalZeroWeightActionEliminator.h"
#include "storm/transformer/zeroWeight/MixedWeightStateSplitter.h"
#include "storm/utility/ExtendedNumber.h"
#include "storm/utility/constants.h"
#include "storm/utility/graph.h"
#include "storm/utility/logging.h"
#include "storm/utility/macros.h"

namespace storm {
namespace modelchecker {
namespace cvar {
namespace preprocessing {

/*!
 * Preprocesses a sparse MDP for the SSP CVaR backend.
 *
 * This normalizes the model to terminal-goal semantics and extracts the
 * choice-based costs and graph information needed by the future Pareto-front VI.
 */
template<typename SparseMdpModelType>
std::vector<typename SparseMdpModelType::ValueType> extractChoiceCostsForSsp(SparseMdpModelType const& model,
                                                                             typename SparseMdpModelType::RewardModelType const& rewardModel,
                                                                             storm::storage::BitVector const& targetStates) {
    using ValueType = typename SparseMdpModelType::ValueType;

    std::vector<ValueType> choiceCosts(model.getNumberOfChoices(), storm::utility::zero<ValueType>());
    bool hasStateRewards = rewardModel.hasStateRewards();
    bool hasStateActionRewards = rewardModel.hasStateActionRewards();

    for (uint64_t state = 0; state < model.getNumberOfStates(); ++state) {
        if (targetStates[state]) {
            continue;
        }

        ValueType stateReward = hasStateRewards ? rewardModel.getStateReward(state) : storm::utility::zero<ValueType>();
        for (uint64_t row = model.getTransitionMatrix().getRowGroupIndices()[state], endRow = model.getTransitionMatrix().getRowGroupIndices()[state + 1];
             row < endRow; ++row) {
            choiceCosts[row] = stateReward;
            if (hasStateActionRewards) {
                choiceCosts[row] += rewardModel.getStateActionReward(row);
            }
        }
    }

    return choiceCosts;
}

template<typename ValueType>
void validatePositiveChoiceCostsOutsideGoals(storm::storage::SparseMatrix<ValueType> const& transitionMatrix, storm::storage::BitVector const& targetStates,
                                             std::vector<ValueType> const& choiceCosts, storm::storage::BitVector const& statesToCheck,
                                             std::string const& valueName = "choice costs") {
    STORM_LOG_ASSERT(statesToCheck.size() == transitionMatrix.getRowGroupCount(), "Expected one check bit per state.");
    ValueType const zero = storm::utility::zero<ValueType>();
    for (uint64_t state : statesToCheck) {
        if (targetStates[state]) {
            continue;
        }
        for (uint64_t row = transitionMatrix.getRowGroupIndices()[state], endRow = transitionMatrix.getRowGroupIndices()[state + 1]; row < endRow; ++row) {
            STORM_LOG_THROW(choiceCosts[row] > zero, storm::exceptions::InvalidPropertyException,
                            "CVaR SSP preprocessing currently requires strictly positive " << valueName << " outside goal states.");
        }
    }
}

template<typename ValueType>
void validatePositiveChoiceCostsOutsideGoals(storm::storage::SparseMatrix<ValueType> const& transitionMatrix, storm::storage::BitVector const& targetStates,
                                             std::vector<ValueType> const& choiceCosts, std::string const& valueName = "choice costs") {
    validatePositiveChoiceCostsOutsideGoals(transitionMatrix, targetStates, choiceCosts, storm::storage::BitVector(transitionMatrix.getRowGroupCount(), true),
                                            valueName);
}

template<typename ValueType>
uint64_t validateAndComputeMaximalChoiceCostOutsideGoals(storm::storage::SparseMatrix<ValueType> const& transitionMatrix,
                                                         storm::storage::BitVector const& targetStates, std::vector<ValueType> const& choiceCosts,
                                                         std::string const& valueName = "choice costs") {
    uint64_t maximalChoiceCost = 0;
    for (uint64_t state = 0; state < transitionMatrix.getRowGroupCount(); ++state) {
        if (targetStates[state]) {
            continue;
        }
        for (uint64_t row = transitionMatrix.getRowGroupIndices()[state], endRow = transitionMatrix.getRowGroupIndices()[state + 1]; row < endRow; ++row) {
            STORM_LOG_THROW(storm::utility::isInteger(choiceCosts[row]), storm::exceptions::InvalidPropertyException,
                            "CVaR SSP preprocessing currently requires integer-valued " << valueName << ".");
            maximalChoiceCost = std::max(maximalChoiceCost, storm::utility::convertNumber<uint64_t>(choiceCosts[row]));
        }
    }
    return maximalChoiceCost;
}

template<typename ValueType>
std::vector<ValueType> computeExpectedCostsToGoal(Environment const& env, storm::storage::SparseMatrix<ValueType> const& transitionMatrix,
                                                  storm::storage::SparseMatrix<ValueType> const& backwardTransitions,
                                                  storm::storage::BitVector const& targetStates, std::vector<ValueType> const& choiceCosts) {
    storm::models::sparse::StandardRewardModel<ValueType> rewardModel(std::nullopt, std::vector<ValueType>(choiceCosts), std::nullopt);
    auto result = storm::modelchecker::helper::SparseMdpPrctlHelper<ValueType, ValueType>::computeReachabilityRewards(
        env, storm::solver::SolveGoal<ValueType, ValueType>(storm::OptimizationDirection::Minimize), transitionMatrix, backwardTransitions, rewardModel,
        targetStates, false, false);
    std::vector<ValueType> expectedCosts;
    expectedCosts.reserve(result.values.size());
    for (auto& value : result.values) {
        STORM_LOG_THROW(storm::utility::isFinite(value), storm::exceptions::UnexpectedException,
                        "Expected costs to reach the target states are unexpectedly infinite.");
        expectedCosts.push_back(std::move(storm::utility::getFinite(value)));
    }
    return expectedCosts;
}

template<typename ValueType>
bool normalizeTargetStatesToAbsorbing(storm::storage::SparseMatrix<ValueType>& transitionMatrix, storm::storage::BitVector const& targetStates) {
    bool normalizedTargetStatesToAbsorbing = false;
    for (auto targetState : targetStates) {
        for (uint64_t row = transitionMatrix.getRowGroupIndices()[targetState], endRow = transitionMatrix.getRowGroupIndices()[targetState + 1]; row < endRow;
             ++row) {
            for (auto const& entry : transitionMatrix.getRow(row)) {
                if (entry.getColumn() != targetState) {
                    normalizedTargetStatesToAbsorbing = true;
                    break;
                }
            }
            if (normalizedTargetStatesToAbsorbing) {
                break;
            }
        }
        if (normalizedTargetStatesToAbsorbing) {
            break;
        }
    }
    if (normalizedTargetStatesToAbsorbing) {
        STORM_LOG_INFO("CVaR SSP preprocessing makes target states absorbing to match terminal-goal semantics.");
        transitionMatrix.makeRowGroupsAbsorbing(targetStates, true);
    }
    return normalizedTargetStatesToAbsorbing;
}

template<typename ValueType>
void validateRewardAlmostSureReachability(storm::storage::SparseMatrix<ValueType> const& transitionMatrix,
                                          storm::storage::SparseMatrix<ValueType> const& backwardTransitions, storm::storage::BitVector const& targetStates,
                                          storm::storage::BitVector const& reachableStates) {
    storm::storage::BitVector prob1AStates =
        storm::utility::graph::performProb1A(transitionMatrix, transitionMatrix.getRowGroupIndices(), backwardTransitions,
                                             storm::storage::BitVector(transitionMatrix.getRowGroupCount(), true), targetStates);
    STORM_LOG_THROW(reachableStates.isSubsetOf(prob1AStates), storm::exceptions::InvalidPropertyException,
                    "CVaR SSP reward preprocessing currently requires all reachable states to reach a goal almost surely under all schedulers.");
}

/*!
 * Adds a forced entry to a non-target initial state with a zero-weight choice.
 * @return The weight added to every run, or zero if no prefix was needed.
 */
template<typename ValueType>
ValueType addInitialPrefixIfNeeded(ZeroWeightTransformation transformation, storm::storage::SparseMatrix<ValueType>& transitionMatrix,
                                   std::vector<ValueType>& choiceWeights, storm::storage::BitVector& targetStates, storm::storage::BitVector& initialStates) {
    uint64_t const initialState = *initialStates.begin();
    if (transformation == ZeroWeightTransformation::Disabled || targetStates.get(initialState)) {
        return storm::utility::zero<ValueType>();
    }
    auto const rows = transitionMatrix.getRowGroupIndices(initialState);
    if (std::none_of(rows.begin(), rows.end(), [&](uint64_t row) { return storm::utility::isZero(choiceWeights[row]); })) {
        return storm::utility::zero<ValueType>();
    }

    uint64_t const prefixState = transitionMatrix.getRowGroupCount();
    uint64_t const prefixRow = transitionMatrix.getRowCount();
    bool const customRowGrouping = !transitionMatrix.hasTrivialRowGrouping();
    storm::storage::SparseMatrixBuilder<ValueType> builder(std::move(transitionMatrix));
    if (customRowGrouping) {
        builder.newRowGroup(prefixRow);
    }
    auto const one = storm::utility::one<ValueType>();
    builder.addNextValue(prefixRow, initialState, one);
    transitionMatrix = builder.build(0, prefixState + 1);
    choiceWeights.push_back(one);
    targetStates.resize(prefixState + 1, false);
    initialStates = storm::storage::BitVector(prefixState + 1, false);
    initialStates.set(prefixState);
    return one;
}

/*!
 * Prepares a normalized SSP matrix for on-the-fly zero-weight PFVI.
 * @param transitionMatrix Matrix with absorbing targets.
 * @param choiceValues One cost or reward per choice row.
 * @param targetStates Target states.
 * @param initialStates Initial states.
 * @return Split matrix, aligned weights, and validated component analysis.
 */
template<typename ValueType>
typename storm::transformer::MixedWeightStateSplitter<ValueType>::Result prepareOnTheFlyZeroWeightModel(
    storm::storage::SparseMatrix<ValueType> const& transitionMatrix, std::vector<ValueType> const& choiceValues, storm::storage::BitVector const& targetStates,
    storm::storage::BitVector const& initialStates) {
    auto split = storm::transformer::MixedWeightStateSplitter<ValueType>::split(transitionMatrix, choiceValues, targetStates, initialStates);
    storm::transformer::ZeroWeightAnalysis<ValueType>::analyzeComponentInterfaces(split.transitionMatrix, split.analysis);
    return split;
}

/*!
 * Prepares the selected zero-weight method while keeping choice values aligned with matrix rows.
 *
 * @param env LP solver settings used by global collapse.
 * @param transformation Selected method.
 * @param transitionMatrix Input and output matrix.
 * @param choiceValues Input and output per-row costs or rewards.
 * @param targetStates Input and output target states.
 * @param initialStates Input and output initial states.
 * @return Component analysis for on-the-fly PFVI, if selected.
 */
template<typename ValueType>
std::optional<typename storm::transformer::ZeroWeightAnalysis<ValueType>::Result> applyZeroWeightTransformation(
    Environment const& env, ZeroWeightTransformation transformation, storm::storage::SparseMatrix<ValueType>& transitionMatrix,
    std::vector<ValueType>& choiceValues, storm::storage::BitVector& targetStates, storm::storage::BitVector& initialStates) {
    std::optional<typename storm::transformer::ZeroWeightAnalysis<ValueType>::Result> analysis;
    if (transformation == ZeroWeightTransformation::GlobalCollapse) {
        auto result =
            storm::transformer::GlobalZeroWeightActionTransformer<ValueType>::collapse(env, transitionMatrix, choiceValues, targetStates, initialStates);
        transitionMatrix = std::move(result.transitionMatrix);
        choiceValues = std::move(result.actionWeights);
        targetStates = std::move(result.targetStates);
        initialStates = std::move(result.initialStates);
    } else if (transformation == ZeroWeightTransformation::LocalElimination) {
        auto result = storm::transformer::LocalZeroWeightActionEliminator<ValueType>::eliminate(transitionMatrix, choiceValues, targetStates, initialStates);
        transitionMatrix = std::move(result.transitionMatrix);
        choiceValues = std::move(result.actionWeights);
        targetStates = std::move(result.targetStates);
        initialStates = std::move(result.initialStates);
    } else if (transformation == ZeroWeightTransformation::OnTheFlyLp) {
        auto result = prepareOnTheFlyZeroWeightModel(transitionMatrix, choiceValues, targetStates, initialStates);
        transitionMatrix = std::move(result.transitionMatrix);
        choiceValues = std::move(result.actionWeights);
        targetStates = std::move(result.targetStates);
        initialStates = std::move(result.initialStates);
        analysis.emplace(std::move(result.analysis));
    }
    STORM_LOG_ASSERT(choiceValues.size() == transitionMatrix.getRowCount(), "Expected one value per transformed choice row.");
    return analysis;
}

template<typename SparseMdpModelType>
SspCvarPreprocessingResult<typename SparseMdpModelType::ValueType> preprocessSspCvar(Environment const& env, SparseMdpModelType const& model,
                                                                                     CvarQueryInformation const& queryInformation,
                                                                                     storm::storage::BitVector const& targetStates) {
    using ValueType = typename SparseMdpModelType::ValueType;

    std::string rewardModelName = queryInformation.rewardModelName.value_or("");
    auto const& rewardModel = model.getRewardModel(rewardModelName);
    if (rewardModelName.empty()) {
        rewardModelName = model.getUniqueRewardModelName();
    }

    STORM_LOG_THROW(queryInformation.optimizationDirection == storm::solver::OptimizationDirection::Minimize, storm::exceptions::InvalidPropertyException,
                    "CVaR SSP preprocessing currently only supports minimizing total costs.");
    STORM_LOG_THROW(queryInformation.interpretation == CvarInterpretation::Cost, storm::exceptions::InvalidPropertyException,
                    "CVaR SSP preprocessing currently only supports the cost interpretation.");

    STORM_LOG_THROW(!rewardModel.hasTransitionRewards(), storm::exceptions::NotImplementedException,
                    "CVaR SSP preprocessing does not support transition rewards.");

    bool liftedStateRewardsToChoiceCosts = rewardModel.hasStateRewards() && !rewardModel.hasStateActionRewards();
    if (liftedStateRewardsToChoiceCosts) {
        STORM_LOG_INFO("CVaR SSP preprocessing lifts state rewards to equivalent per-choice costs.");
    }

    auto transitionMatrix = model.getTransitionMatrix();
    auto transformedTargetStates = targetStates;
    auto transformedInitialStates = model.getInitialStates();
    bool normalizedTargetStatesToAbsorbing = normalizeTargetStatesToAbsorbing(transitionMatrix, transformedTargetStates);
    auto choiceCosts = extractChoiceCostsForSsp(model, rewardModel, transformedTargetStates);

    auto const zeroWeightTransformation = env.modelchecker().cvar().getZeroWeightTransformation();
    auto const initialPrefixWeight =
        addInitialPrefixIfNeeded(zeroWeightTransformation, transitionMatrix, choiceCosts, transformedTargetStates, transformedInitialStates);
    auto zeroWeightAnalysis =
        applyZeroWeightTransformation(env, zeroWeightTransformation, transitionMatrix, choiceCosts, transformedTargetStates, transformedInitialStates);

    auto backwardTransitions = transitionMatrix.transpose(true);
    auto reachableStates = storm::utility::graph::getReachableStates(transitionMatrix, transformedInitialStates,
                                                                     storm::storage::BitVector(transitionMatrix.getRowGroupCount(), true),
                                                                     storm::storage::BitVector(transitionMatrix.getRowGroupCount(), false));
    auto properStates = storm::utility::graph::performProb1E(transitionMatrix, transitionMatrix.getRowGroupIndices(), backwardTransitions,
                                                             storm::storage::BitVector(transitionMatrix.getRowGroupCount(), true), transformedTargetStates);
    STORM_LOG_THROW(reachableStates.isSubsetOf(properStates), storm::exceptions::InvalidPropertyException,
                    "CVaR SSP preprocessing currently requires a proper policy from every reachable state.");
    if (zeroWeightTransformation == ZeroWeightTransformation::Disabled) {
        validatePositiveChoiceCostsOutsideGoals(transitionMatrix, transformedTargetStates, choiceCosts);
    } else if (zeroWeightTransformation != ZeroWeightTransformation::OnTheFlyLp) {
        validatePositiveChoiceCostsOutsideGoals(transitionMatrix, transformedTargetStates, choiceCosts, reachableStates);
    }
    uint64_t maximalChoiceCost = validateAndComputeMaximalChoiceCostOutsideGoals(transitionMatrix, transformedTargetStates, choiceCosts);
    auto expectedCostsToGoal = computeExpectedCostsToGoal(env, transitionMatrix, backwardTransitions, transformedTargetStates, choiceCosts);

    return {rewardModelName,
            *transformedInitialStates.begin(),
            std::move(transformedTargetStates),
            std::move(reachableStates),
            liftedStateRewardsToChoiceCosts,
            normalizedTargetStatesToAbsorbing,
            maximalChoiceCost,
            std::move(choiceCosts),
            std::move(expectedCostsToGoal),
            std::move(transitionMatrix),
            std::move(zeroWeightAnalysis),
            initialPrefixWeight};
}

template<typename SparseMdpModelType>
SspCvarPreprocessingResult<typename SparseMdpModelType::ValueType> preprocessSspRewardCvar(Environment const& env, SparseMdpModelType const& model,
                                                                                           CvarQueryInformation const& queryInformation,
                                                                                           storm::storage::BitVector const& targetStates) {
    using ValueType = typename SparseMdpModelType::ValueType;

    std::string rewardModelName = queryInformation.rewardModelName.value_or("");
    auto const& rewardModel = model.getRewardModel(rewardModelName);
    if (rewardModelName.empty()) {
        rewardModelName = model.getUniqueRewardModelName();
    }

    STORM_LOG_THROW(queryInformation.optimizationDirection == storm::solver::OptimizationDirection::Maximize, storm::exceptions::InvalidPropertyException,
                    "CVaR SSP reward preprocessing currently only supports maximizing total rewards.");
    STORM_LOG_THROW(queryInformation.interpretation == CvarInterpretation::Reward, storm::exceptions::InvalidPropertyException,
                    "CVaR SSP reward preprocessing requires the reward interpretation.");

    STORM_LOG_THROW(!rewardModel.hasTransitionRewards(), storm::exceptions::NotImplementedException,
                    "CVaR SSP preprocessing does not support transition rewards.");

    bool liftedStateRewardsToChoiceCosts = rewardModel.hasStateRewards() && !rewardModel.hasStateActionRewards();
    if (liftedStateRewardsToChoiceCosts) {
        STORM_LOG_INFO("CVaR SSP preprocessing lifts state rewards to equivalent per-choice rewards.");
    }

    auto transitionMatrix = model.getTransitionMatrix();
    auto transformedTargetStates = targetStates;
    auto transformedInitialStates = model.getInitialStates();
    bool normalizedTargetStatesToAbsorbing = normalizeTargetStatesToAbsorbing(transitionMatrix, transformedTargetStates);
    auto choiceRewards = extractChoiceCostsForSsp(model, rewardModel, transformedTargetStates);

    auto const zeroWeightTransformation = env.modelchecker().cvar().getZeroWeightTransformation();
    auto const initialPrefixWeight =
        addInitialPrefixIfNeeded(zeroWeightTransformation, transitionMatrix, choiceRewards, transformedTargetStates, transformedInitialStates);
    auto zeroWeightAnalysis =
        applyZeroWeightTransformation(env, zeroWeightTransformation, transitionMatrix, choiceRewards, transformedTargetStates, transformedInitialStates);

    auto backwardTransitions = transitionMatrix.transpose(true);
    auto reachableStates = storm::utility::graph::getReachableStates(transitionMatrix, transformedInitialStates,
                                                                     storm::storage::BitVector(transitionMatrix.getRowGroupCount(), true),
                                                                     storm::storage::BitVector(transitionMatrix.getRowGroupCount(), false));

    uint64_t const initialState = *transformedInitialStates.begin();
    validateRewardAlmostSureReachability(transitionMatrix, backwardTransitions, transformedTargetStates, reachableStates);

    if (zeroWeightTransformation == ZeroWeightTransformation::Disabled) {
        validatePositiveChoiceCostsOutsideGoals(transitionMatrix, transformedTargetStates, choiceRewards, "choice rewards");
    } else if (zeroWeightTransformation != ZeroWeightTransformation::OnTheFlyLp) {
        validatePositiveChoiceCostsOutsideGoals(transitionMatrix, transformedTargetStates, choiceRewards, reachableStates, "choice rewards");
    }
    uint64_t maximalChoiceReward = validateAndComputeMaximalChoiceCostOutsideGoals(transitionMatrix, transformedTargetStates, choiceRewards, "choice rewards");

    return {rewardModelName,
            initialState,
            std::move(transformedTargetStates),
            std::move(reachableStates),
            liftedStateRewardsToChoiceCosts,
            normalizedTargetStatesToAbsorbing,
            maximalChoiceReward,
            std::move(choiceRewards),
            std::vector<ValueType>(),
            std::move(transitionMatrix),
            std::move(zeroWeightAnalysis),
            initialPrefixWeight};
}

}  // namespace preprocessing
}  // namespace cvar
}  // namespace modelchecker
}  // namespace storm
