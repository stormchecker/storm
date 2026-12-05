#pragma once

#include <optional>

#include "storm/dd/DdType.h"
#include "storm/exceptions/NotSupportedException.h"
#include "storm/logic/Formula.h"
#include "storm/models/sparse/Model.h"
#include "storm/models/symbolic/Ctmc.h"
#include "storm/transformer/bisimulation/dd/BisimulationDecomposition.h"
#include "storm/transformer/bisimulation/dd/BisimulationOptions.h"
#include "storm/transformer/bisimulation/sparse/Bisimulation.h"
#include "storm/utility/macros.h"

namespace storm {
namespace api {

template<typename ValueType>
std::shared_ptr<storm::models::sparse::Model<ValueType>> performBisimulationMinimization(
    std::shared_ptr<storm::models::sparse::Model<ValueType>> const& model, std::vector<std::shared_ptr<storm::logic::Formula const>> const& formulas = {},
    storm::bisimulation::Options const& options = {}) {
    return storm::bisimulation::performBisimulationMinimization<ValueType>(*model, formulas, options).quotient;
}

namespace detail {
/*!
 * Returns true if bisimulation minimization w.r.t. the given formulas has to preserve instantaneous rewards, i.e., if one of the formulas contains an
 * instantaneous reward formula or if no formulas are given (in which case all properties are preserved).
 */
inline bool preservesInstantaneousRewards(std::vector<std::shared_ptr<storm::logic::Formula const>> const& formulas) {
    bool result = formulas.empty();
    for (auto const& formula : formulas) {
        formula->traverse([&result](storm::logic::Formula const& subformula) {
            result |= subformula.isInstantaneousRewardFormula();
            return !result;
        });
    }
    return result;
}
}  // namespace detail

template<storm::dd::DdType DdType, typename ValueType, typename ExportValueType = ValueType>
typename std::enable_if<DdType == storm::dd::DdType::Sylvan || std::is_same<ValueType, double>::value,
                        std::shared_ptr<storm::models::Model<ExportValueType>>>::type
performBisimulationMinimization(std::shared_ptr<storm::models::symbolic::Model<DdType, ValueType>> const& model,
                                std::vector<std::shared_ptr<storm::logic::Formula const>> const& formulas,
                                storm::bisimulation::BisimulationType const& bisimulationType = storm::bisimulation::BisimulationType::Strong,
                                storm::dd::bisimulation::SignatureMode const& mode = storm::dd::bisimulation::SignatureMode::Eager,
                                storm::dd::bisimulation::QuotientFormat const& quotientFormat = storm::dd::bisimulation::QuotientFormat::Dd,
                                storm::dd::bisimulation::BisimulationOptions const& bisimulationOptions = storm::dd::bisimulation::BisimulationOptions()) {
    STORM_LOG_THROW(model->isOfType(storm::models::ModelType::Dtmc) || model->isOfType(storm::models::ModelType::Ctmc) ||
                        model->isOfType(storm::models::ModelType::Mdp) || model->isOfType(storm::models::ModelType::MarkovAutomaton),
                    storm::exceptions::NotSupportedException, "Symbolic bisimulation minimization is currently only available for DTMCs, CTMCs, MDPs and MAs.");
    STORM_LOG_THROW(bisimulationType == storm::bisimulation::BisimulationType::Strong, storm::exceptions::NotSupportedException,
                    "Currently only strong bisimulation is supported.");

    std::shared_ptr<storm::models::Model<ExportValueType>> result;
    model->getManager().execute([&]() {
        // Try to get rid of non state-rewards to ease the bisimulation computation. For deterministic models, this adds the state-action rewards to the
        // state rewards, which changes the value of instantaneous reward formulas. We therefore keep the rewards as they are if such formulas (or, if no
        // formulas are given, all properties) need to be preserved.
        if (model->isNondeterministicModel() || !detail::preservesInstantaneousRewards(formulas)) {
            model->reduceToStateBasedRewards();
        } else {
            // The partition refinement does not support transition rewards, so fold them into the state-action rewards, which keeps the state rewards
            // as they are. State-action rewards of CTMCs are earned per jump, so weigh the transition rewards with the jump probabilities.
            std::optional<storm::dd::Add<DdType, ValueType>> probabilityMatrix;
            for (auto& rewardModel : model->getRewardModels()) {
                if (rewardModel.second.hasTransitionRewards()) {
                    if (!probabilityMatrix) {
                        probabilityMatrix = model->isOfType(storm::models::ModelType::Ctmc)
                                                ? model->template as<storm::models::symbolic::Ctmc<DdType, ValueType>>()->computeProbabilityMatrix()
                                                : model->getTransitionMatrix();
                    }
                    rewardModel.second.reduceToStateBasedRewards(*probabilityMatrix, model->getRowVariables(), model->getColumnVariables(), false);
                }
            }
        }

        storm::dd::BisimulationDecomposition<DdType, ValueType, ExportValueType> decomposition(*model, formulas, bisimulationType, bisimulationOptions);
        decomposition.compute(mode);
        result = decomposition.getQuotient(quotientFormat);
    });
    return result;
}

template<storm::dd::DdType DdType, typename ValueType, typename ExportValueType = ValueType>
typename std::enable_if<DdType != storm::dd::DdType::Sylvan && !std::is_same<ValueType, double>::value,
                        std::shared_ptr<storm::models::Model<ExportValueType>>>::type
performBisimulationMinimization(std::shared_ptr<storm::models::symbolic::Model<DdType, ValueType>> const&,
                                std::vector<std::shared_ptr<storm::logic::Formula const>> const&,
                                storm::bisimulation::BisimulationType const& = storm::bisimulation::BisimulationType::Strong,
                                storm::dd::bisimulation::SignatureMode const& = storm::dd::bisimulation::SignatureMode::Eager,
                                storm::dd::bisimulation::QuotientFormat const& = storm::dd::bisimulation::QuotientFormat::Dd,
                                storm::dd::bisimulation::BisimulationOptions const& = storm::dd::bisimulation::BisimulationOptions()) {
    STORM_LOG_THROW(false, storm::exceptions::NotSupportedException,
                    "Symbolic bisimulation minimization is not supported for this combination of DD library and value type.");
    return nullptr;
}

}  // namespace api
}  // namespace storm
