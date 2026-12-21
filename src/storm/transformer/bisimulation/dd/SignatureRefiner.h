#pragma once

#include <memory>

#include "storm/transformer/bisimulation/dd/BisimulationOptions.h"
#include "storm/transformer/bisimulation/dd/Partition.h"
#include "storm/transformer/bisimulation/dd/Signature.h"

namespace storm {
namespace dd {
namespace bisimulation {

template<typename ValueType>
class SignatureRefinerInterface;

template<typename ValueType>
class SignatureRefiner {
   public:
    SignatureRefiner(storm::dd::DdManager const& manager, storm::expressions::Variable const& blockVariable,
                     std::set<storm::expressions::Variable> const& stateRowVariables, std::set<storm::expressions::Variable> const& stateColumnVariables,
                     bool shiftStateVariables, std::set<storm::expressions::Variable> const& nondeterminismVariables,
                     BisimulationOptions const& bisimulationOptions);

    Partition<ValueType> refine(Partition<ValueType> const& oldPartition, Signature<ValueType> const& signature);

   private:
    // The manager responsible for the DDs.
    storm::dd::DdManager const* manager;

    // The internal refiner.
    std::shared_ptr<SignatureRefinerInterface<ValueType>> internalRefiner;
};

}  // namespace bisimulation
}  // namespace dd
}  // namespace storm
