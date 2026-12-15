#include "storm/transformer/bisimulation/dd/PartitionRefiner.h"

#include "storm/models/symbolic/StandardRewardModel.h"

#include "storm/dd/DdManager.h"

#include "storm/exceptions/NotSupportedException.h"
#include "storm/utility/macros.h"

namespace storm {
namespace dd {
namespace bisimulation {

template<typename ValueType>
PartitionRefiner<ValueType>::PartitionRefiner(storm::models::symbolic::Model<ValueType> const& model, Partition<ValueType> const& initialStatePartition,
                                              BisimulationOptions const& bisimulationOptions)
    : status(Status::Initialized),
      refinements(0),
      statePartition(initialStatePartition),
      signatureComputer(model),
      signatureRefiner(model.getManager(), statePartition.getBlockVariable(), model.getRowAndNondeterminismVariables(), model.getColumnVariables(),
                       !model.isNondeterministicModel(), model.getNondeterminismVariables(), bisimulationOptions),
      totalSignatureTime(0),
      totalRefinementTime(0) {
    // Intentionally left empty.
}

template<typename ValueType>
bool PartitionRefiner<ValueType>::refine(SignatureMode const& mode) {
    Partition<ValueType> newStatePartition = this->internalRefine(signatureComputer, signatureRefiner, statePartition, statePartition, mode);
    if (statePartition.getNumberOfBlocks() == newStatePartition.getNumberOfBlocks()) {
        this->status = Status::FixedPoint;
        return false;
    } else {
        this->statePartition = newStatePartition;
        return true;
    }
}

template<typename ValueType>
Partition<ValueType> PartitionRefiner<ValueType>::internalRefine(SignatureComputer<ValueType>& signatureComputer, SignatureRefiner<ValueType>& signatureRefiner,
                                                                 Partition<ValueType> const& oldPartition, Partition<ValueType> const& targetPartition,
                                                                 SignatureMode const& mode) {
    auto start = std::chrono::high_resolution_clock::now();

    if (this->status != Status::FixedPoint) {
        this->status = Status::InComputation;

        signatureComputer.setSignatureMode(mode);

        std::chrono::milliseconds::rep signatureTime = 0;
        std::chrono::milliseconds::rep refinementTime = 0;

        bool refined = false;
        uint64_t index = 0;
        Partition<ValueType> newPartition;
        auto signatureIterator = signatureComputer.compute(targetPartition);
        while (signatureIterator.hasNext() && !refined) {
            auto signatureStart = std::chrono::high_resolution_clock::now();
            auto signature = signatureIterator.next();
            auto signatureEnd = std::chrono::high_resolution_clock::now();
            totalSignatureTime += (signatureEnd - signatureStart);
            STORM_LOG_TRACE("Signature " << refinements << "[" << index << "] DD has " << signature.getSignatureAdd().getNodeCount() << " nodes.");

            auto refinementStart = std::chrono::high_resolution_clock::now();
            newPartition = signatureRefiner.refine(oldPartition, signature);
            auto refinementEnd = std::chrono::high_resolution_clock::now();
            totalRefinementTime += (refinementEnd - refinementStart);

            signatureTime += std::chrono::duration_cast<std::chrono::milliseconds>(signatureEnd - signatureStart).count();
            refinementTime = std::chrono::duration_cast<std::chrono::milliseconds>(refinementEnd - refinementStart).count();

            // Potentially exit early in case we have refined the partition already.
            if (newPartition.getNumberOfBlocks() > oldPartition.getNumberOfBlocks()) {
                refined = true;
            }
        }

        auto totalTimeInRefinement = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now() - start).count();
        STORM_LOG_INFO("Refinement " << refinements << " produced " << newPartition.getNumberOfBlocks() << " blocks and was completed in "
                                     << totalTimeInRefinement << "ms (signature: " << signatureTime << "ms, refinement: " << refinementTime << "ms).");
        ++refinements;
        return newPartition;
    } else {
        return oldPartition;
    }
}

template<typename ValueType>
Partition<ValueType> PartitionRefiner<ValueType>::internalRefine(Signature<ValueType> const& signature, SignatureRefiner<ValueType>& signatureRefiner,
                                                                 Partition<ValueType> const& oldPartition) {
    STORM_LOG_TRACE("Signature " << refinements << " DD has " << signature.getSignatureAdd().getNodeCount() << " nodes.");
    auto refinementStart = std::chrono::high_resolution_clock::now();
    auto newPartition = signatureRefiner.refine(oldPartition, signature);
    auto refinementEnd = std::chrono::high_resolution_clock::now();
    totalRefinementTime += (refinementEnd - refinementStart);

    ++refinements;
    return newPartition;
}

template<typename ValueType>
bool PartitionRefiner<ValueType>::refineWrtRewardModel(storm::models::symbolic::StandardRewardModel<ValueType> const& rewardModel) {
    STORM_LOG_THROW(!rewardModel.hasTransitionRewards(), storm::exceptions::NotSupportedException,
                    "Symbolic bisimulation currently does not support transition rewards.");
    STORM_LOG_TRACE("Refining with respect to reward model.");
    bool result = false;
    if (rewardModel.hasStateRewards()) {
        result |= refineWrtStateRewards(rewardModel.getStateRewardVector());
    }
    if (rewardModel.hasStateActionRewards()) {
        result |= refineWrtStateActionRewards(rewardModel.getStateActionRewardVector());
    }
    return result;
}

template<typename ValueType>
bool PartitionRefiner<ValueType>::refineWrtStateRewards(storm::dd::Add<ValueType> const& stateRewards) {
    STORM_LOG_TRACE("Refining with respect to state rewards.");
    Partition<ValueType> newPartition = signatureRefiner.refine(statePartition, Signature<ValueType>(stateRewards));
    if (newPartition == statePartition) {
        return false;
    } else {
        this->statePartition = newPartition;
        return true;
    }
}

template<typename ValueType>
bool PartitionRefiner<ValueType>::refineWrtStateActionRewards(storm::dd::Add<ValueType> const& stateActionRewards) {
    STORM_LOG_TRACE("Refining with respect to state-action rewards.");
    // By default, we treat state-action rewards just like state-rewards, which works for DTMCs and CTMCs.
    return refineWrtStateRewards(stateActionRewards);
}

template<typename ValueType>
Partition<ValueType> const& PartitionRefiner<ValueType>::getStatePartition() const {
    return statePartition;
}

template<typename ValueType>
Signature<ValueType> PartitionRefiner<ValueType>::getFullSignature() const {
    return signatureComputer.getFullSignature(statePartition);
}

template<typename ValueType>
Status PartitionRefiner<ValueType>::getStatus() const {
    return status;
}

template<typename ValueType>
std::chrono::high_resolution_clock::duration PartitionRefiner<ValueType>::getTotalSignatureTime() const {
    return totalSignatureTime;
}

template<typename ValueType>
std::chrono::high_resolution_clock::duration PartitionRefiner<ValueType>::getTotalRefinementTime() const {
    return totalRefinementTime;
}

template class PartitionRefiner<double>;
template class PartitionRefiner<storm::RationalNumber>;
template class PartitionRefiner<storm::RationalFunction>;

}  // namespace bisimulation
}  // namespace dd
}  // namespace storm
