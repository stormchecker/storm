#include "storm/transformer/bisimulation/dd/Signature.h"

namespace storm {
namespace dd {
namespace bisimulation {

template<typename ValueType>
Signature<ValueType>::Signature(storm::dd::Add<ValueType> const& signatureAdd) : signatureAdd(signatureAdd) {
    // Intentionally left empty.
}

template<typename ValueType>
storm::dd::Add<ValueType> const& Signature<ValueType>::getSignatureAdd() const {
    return signatureAdd;
}

template class Signature<double>;
template class Signature<storm::RationalNumber>;
template class Signature<storm::RationalFunction>;

}  // namespace bisimulation
}  // namespace dd
}  // namespace storm
