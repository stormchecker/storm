#pragma once

#include "storm/transformer/bisimulation/dd/BisimulationOptions.h"
#include "storm/transformer/bisimulation/dd/Partition.h"
#include "storm/transformer/bisimulation/dd/Status.h"

#include "storm/transformer/bisimulation/dd/SignatureComputer.h"
#include "storm/transformer/bisimulation/dd/SignatureRefiner.h"

namespace storm {
namespace models {
namespace symbolic {
template<typename ValueType>
class Model;
}
}  // namespace models

namespace dd {
namespace bisimulation {

template<typename ValueType>
class PartitionRefiner {
   public:
    PartitionRefiner(storm::models::symbolic::Model<ValueType> const& model, Partition<ValueType> const& initialStatePartition,
                     BisimulationOptions const& bisimulationOptions);

    virtual ~PartitionRefiner() = default;

    /*!
     * Refines the partition.
     *
     * @param mode The signature mode to use.
     * @return False iff the partition is stable and no refinement was actually performed.
     */
    virtual bool refine(SignatureMode const& mode = SignatureMode::Eager);

    /*!
     * Refines the partition wrt. to the reward model.
     * @return True iff the partition is stable and no refinement was actually performed.
     */
    bool refineWrtRewardModel(storm::models::symbolic::StandardRewardModel<ValueType> const& rewardModel);

    /*!
     * Retrieves the current state partition in the refinement process.
     */
    Partition<ValueType> const& getStatePartition() const;

    /*!
     * Retrieves the full signature of all states wrt. the current state partition.
     */
    Signature<ValueType> getFullSignature() const;

    /*!
     * Retrieves the status of the refinement process.
     */
    Status getStatus() const;

    std::chrono::high_resolution_clock::duration getTotalSignatureTime() const;
    std::chrono::high_resolution_clock::duration getTotalRefinementTime() const;

   protected:
    Partition<ValueType> internalRefine(SignatureComputer<ValueType>& stateSignatureComputer, SignatureRefiner<ValueType>& signatureRefiner,
                                        Partition<ValueType> const& oldPartition, Partition<ValueType> const& targetPartition,
                                        SignatureMode const& mode = SignatureMode::Eager);
    Partition<ValueType> internalRefine(Signature<ValueType> const& signature, SignatureRefiner<ValueType>& signatureRefiner,
                                        Partition<ValueType> const& oldPartition);

    virtual bool refineWrtStateRewards(storm::dd::Add<ValueType> const& stateRewards);
    virtual bool refineWrtStateActionRewards(storm::dd::Add<ValueType> const& stateActionRewards);

    // The current status.
    Status status;

    // The number of refinements that were made.
    uint64_t refinements;

    // The state partition in the refinement process. Initially set to the initial partition.
    Partition<ValueType> statePartition;

    // The object used to compute the signatures.
    SignatureComputer<ValueType> signatureComputer;

    // The object used to refine the state partition based on the signatures.
    SignatureRefiner<ValueType> signatureRefiner;

    // Time measurements.
    std::chrono::high_resolution_clock::duration totalSignatureTime;
    std::chrono::high_resolution_clock::duration totalRefinementTime;
};

}  // namespace bisimulation
}  // namespace dd
}  // namespace storm
