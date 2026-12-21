#pragma once

#include "storm-config.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/sylvan/InternalSylvanBdd.h"
#include "storm/dd/sylvan/utility.h"
#include "storm/transformer/bisimulation/dd/InternalSignatureRefiner.h"

namespace storm {
namespace dd {
class DdManager;

template<typename ValueType>
class Add;

namespace bisimulation {

class InternalSylvanSignatureRefinerBase {
   public:
    InternalSylvanSignatureRefinerBase(storm::dd::DdManager const& manager, storm::expressions::Variable const& blockVariable,
                                       std::set<storm::expressions::Variable> const& stateVariables, storm::dd::Bdd const& nondeterminismVariables,
                                       storm::dd::Bdd const& nonBlockVariables, InternalSignatureRefinerOptions const& options);

#ifdef STORM_HAVE_SYLVAN
    storm::dd::DdManager const& manager;
    storm::expressions::Variable blockVariable;
    std::set<storm::expressions::Variable> stateVariables;

    storm::dd::Bdd nondeterminismVariables;
    storm::dd::Bdd nonBlockVariables;

    // The provided options.
    InternalSignatureRefinerOptions options;

    uint64_t numberOfBlockVariables;

    storm::dd::Bdd blockCube;

    // The current number of blocks of the new partition.
    uint64_t nextFreeBlockIndex;

    // The number of completed refinements.
    uint64_t numberOfRefinements;

    // Data used by sylvan implementation.
    std::vector<BDD> signatures;
    uint64_t currentCapacity;
    std::vector<uint64_t> table;
    std::vector<uint64_t> oldTable;
    uint64_t resizeFlag;
#endif
};

template<typename ValueType>
class InternalSignatureRefiner<storm::dd::DdType::Sylvan, ValueType> : public InternalSylvanSignatureRefinerBase, public SignatureRefinerInterface<ValueType> {
   public:
    InternalSignatureRefiner(storm::dd::DdManager const& manager, storm::expressions::Variable const& blockVariable,
                             std::set<storm::expressions::Variable> const& stateVariables, storm::dd::Bdd const& nondeterminismVariables,
                             storm::dd::Bdd const& nonBlockVariables, InternalSignatureRefinerOptions const& options);

    Partition<ValueType> refine(Partition<ValueType> const& oldPartition, Signature<ValueType> const& signature) override;

   private:
#ifdef STORM_HAVE_SYLVAN
    void clearCaches();

    std::pair<storm::dd::Bdd, boost::optional<storm::dd::Bdd>> refine(Partition<ValueType> const& oldPartition, storm::dd::Add<ValueType> const& signatureAdd);
#endif
};

}  // namespace bisimulation
}  // namespace dd
}  // namespace storm
