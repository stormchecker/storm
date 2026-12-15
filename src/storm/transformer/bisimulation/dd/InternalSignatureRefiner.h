#pragma once

#include "storm/dd/DdType.h"
#include "storm/transformer/bisimulation/dd/BisimulationOptions.h"

namespace storm {
namespace dd {
namespace bisimulation {

template<typename ValueType>
class Partition;

template<typename ValueType>
class Signature;

/// The backend-independent interface of the backend-specific signature refiners.
template<typename ValueType>
class SignatureRefinerInterface {
   public:
    virtual ~SignatureRefinerInterface() = default;
    virtual Partition<ValueType> refine(Partition<ValueType> const& oldPartition, Signature<ValueType> const& signature) = 0;
};

template<storm::dd::DdType DdType, typename ValueType>
class InternalSignatureRefiner;

struct InternalSignatureRefinerOptions {
    InternalSignatureRefinerOptions(bool shiftStateVariables, BisimulationOptions const& bisimulationOptions);

    bool shiftStateVariables;
    bool reuseBlockNumbers;
    bool createChangedStates;
};

class ReuseWrapper {
   public:
    ReuseWrapper();
    ReuseWrapper(bool value);

    bool isReused() const;
    void setReused();

   private:
    bool value;
};

}  // namespace bisimulation
}  // namespace dd
}  // namespace storm
