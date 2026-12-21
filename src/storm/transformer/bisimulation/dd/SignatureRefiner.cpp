#include "storm/transformer/bisimulation/dd/SignatureRefiner.h"

#include "storm/dd/DdManager.h"
#include "storm/dd/backend/DdBackends.h"
#include "storm/transformer/bisimulation/dd/InternalCuddSignatureRefiner.h"
#include "storm/transformer/bisimulation/dd/InternalSignatureRefiner.h"
#include "storm/transformer/bisimulation/dd/InternalSylvanSignatureRefiner.h"

namespace storm {
namespace dd {
namespace bisimulation {

template<typename ValueType>
SignatureRefiner<ValueType>::SignatureRefiner(storm::dd::DdManager const& manager, storm::expressions::Variable const& blockVariable,
                                              std::set<storm::expressions::Variable> const& stateRowVariables,
                                              std::set<storm::expressions::Variable> const& stateColumnVariables, bool shiftStateVariables,
                                              std::set<storm::expressions::Variable> const& nondeterminismVariables,
                                              BisimulationOptions const& bisimulationOptions)
    : manager(&manager) {
    storm::dd::Bdd nonBlockVariablesCube = manager.getBddOne();
    storm::dd::Bdd nondeterminismVariablesCube = manager.getBddOne();
    for (auto const& var : nondeterminismVariables) {
        auto cube = manager.getMetaVariable(var).getCube();
        nonBlockVariablesCube &= cube;
        nondeterminismVariablesCube &= cube;
    }
    for (auto const& var : stateRowVariables) {
        auto cube = manager.getMetaVariable(var).getCube();
        nonBlockVariablesCube &= cube;
    }

    storm::dd::dispatchDdTypeSupporting<ValueType>(manager.getDdType(), [&]<storm::dd::DdType DdType>() {
        internalRefiner = std::make_shared<InternalSignatureRefiner<DdType, ValueType>>(
            manager, blockVariable, shiftStateVariables ? stateColumnVariables : stateRowVariables, nondeterminismVariablesCube, nonBlockVariablesCube,
            InternalSignatureRefinerOptions(shiftStateVariables, bisimulationOptions));
    });
}

template<typename ValueType>
Partition<ValueType> SignatureRefiner<ValueType>::refine(Partition<ValueType> const& oldPartition, Signature<ValueType> const& signature) {
    Partition<ValueType> result = internalRefiner->refine(oldPartition, signature);
    return result;
}

template class SignatureRefiner<double>;
template class SignatureRefiner<storm::RationalNumber>;
template class SignatureRefiner<storm::RationalFunction>;

}  // namespace bisimulation
}  // namespace dd
}  // namespace storm
