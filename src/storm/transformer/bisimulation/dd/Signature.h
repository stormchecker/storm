#pragma once

#include "storm/transformer/bisimulation/dd/Partition.h"

namespace storm {
namespace dd {
namespace bisimulation {

template<typename ValueType>
class Signature {
   public:
    Signature() = default;
    Signature(storm::dd::Add<ValueType> const& signatureAdd);

    storm::dd::Add<ValueType> const& getSignatureAdd() const;

   private:
    storm::dd::Add<ValueType> signatureAdd;
};

}  // namespace bisimulation
}  // namespace dd
}  // namespace storm
