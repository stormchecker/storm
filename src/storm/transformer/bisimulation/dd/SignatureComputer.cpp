#include "storm/transformer/bisimulation/dd/SignatureComputer.h"

#include "storm/dd/DdManager.h"

#include "storm/models/symbolic/StandardRewardModel.h"

#include "storm/exceptions/IllegalArgumentException.h"
#include "storm/exceptions/OutOfRangeException.h"
#include "storm/utility/macros.h"

namespace storm {
namespace dd {
namespace bisimulation {

template<typename ValueType>
SignatureIterator<ValueType>::SignatureIterator(SignatureComputer<ValueType> const& signatureComputer, Partition<ValueType> const& partition)
    : signatureComputer(signatureComputer), partition(partition), position(0) {
    // Intentionally left empty.
}

template<typename ValueType>
bool SignatureIterator<ValueType>::hasNext() const {
    switch (signatureComputer.getSignatureMode()) {
        case SignatureMode::Qualitative:
        case SignatureMode::Eager:
            return position < 1;
        case SignatureMode::Lazy:
            return position < 2;
    }
    STORM_LOG_THROW(false, storm::exceptions::IllegalArgumentException, "Unknown SignatureMode.");
}

template<typename ValueType>
Signature<ValueType> SignatureIterator<ValueType>::next() {
    auto mode = signatureComputer.getSignatureMode();
    STORM_LOG_THROW(
        (mode == SignatureMode::Eager && position < 1) || (mode == SignatureMode::Lazy && position < 2) || (mode == SignatureMode::Qualitative && position < 1),
        storm::exceptions::OutOfRangeException, "Iterator is out of range.");
    Signature<ValueType> result;

    if (mode == SignatureMode::Eager) {
        if (position == 0) {
            result = signatureComputer.getFullSignature(partition);
        }
    } else if (mode == SignatureMode::Lazy) {
        if (position == 0) {
            result = signatureComputer.getQualitativeSignature(partition);
        } else {
            result = signatureComputer.getFullSignature(partition);
        }
    } else if (mode == SignatureMode::Qualitative) {
        if (position == 0) {
            result = signatureComputer.getQualitativeSignature(partition);
        }
    } else {
        STORM_LOG_ASSERT(false, "Unknown signature mode.");
    }

    ++position;
    return result;
}

template<typename ValueType>
SignatureComputer<ValueType>::SignatureComputer(storm::models::symbolic::Model<ValueType> const& model, SignatureMode const& mode, bool ensureQualitative)
    : SignatureComputer(model.getTransitionMatrix(), boost::none, model.getColumnVariables(), mode, ensureQualitative) {
    // Intentionally left empty.
}

template<typename ValueType>
SignatureComputer<ValueType>::SignatureComputer(storm::dd::Add<ValueType> const& transitionMatrix,
                                                std::set<storm::expressions::Variable> const& columnVariables, SignatureMode const& mode,
                                                bool ensureQualitative)
    : SignatureComputer(transitionMatrix, boost::none, columnVariables, mode, ensureQualitative) {
    // Intentionally left empty.
}

template<typename ValueType>
SignatureComputer<ValueType>::SignatureComputer(storm::dd::Bdd const& qualitativeTransitionMatrix,
                                                std::set<storm::expressions::Variable> const& columnVariables, SignatureMode const& mode,
                                                bool ensureQualitative)
    : SignatureComputer(qualitativeTransitionMatrix.template toAdd<ValueType>(), boost::none, columnVariables, mode, ensureQualitative) {
    // Intentionally left empty.
}

template<typename ValueType>
SignatureComputer<ValueType>::SignatureComputer(storm::dd::Add<ValueType> const& transitionMatrix,
                                                boost::optional<storm::dd::Bdd> const& qualitativeTransitionMatrix,
                                                std::set<storm::expressions::Variable> const& columnVariables, SignatureMode const& mode,
                                                bool ensureQualitative)
    : transitionMatrix(transitionMatrix), columnVariables(columnVariables), mode(mode), ensureQualitative(ensureQualitative) {
    if (this->transitionMatrix.getDdType() == storm::dd::DdType::Sylvan) {
        this->transitionMatrix =
            this->transitionMatrix.notZero().ite(this->transitionMatrix, this->transitionMatrix.getDdManager().template getAddUndefined<ValueType>());
    }

    if (qualitativeTransitionMatrix) {
        if (this->transitionMatrix.getDdType() == storm::dd::DdType::Sylvan || ensureQualitative) {
            this->transitionMatrix01 = qualitativeTransitionMatrix.get();
        } else {
            this->transitionMatrix01 = qualitativeTransitionMatrix.get().template toAdd<ValueType>();
        }
    }
}

template<typename ValueType>
SignatureIterator<ValueType> SignatureComputer<ValueType>::compute(Partition<ValueType> const& partition) {
    return SignatureIterator<ValueType>(*this, partition);
}

template<typename ValueType>
void SignatureComputer<ValueType>::setSignatureMode(SignatureMode const& newMode) {
    this->mode = newMode;
}

template<typename ValueType>
SignatureMode const& SignatureComputer<ValueType>::getSignatureMode() const {
    return mode;
}

template<typename ValueType>
Signature<ValueType> SignatureComputer<ValueType>::getFullSignature(Partition<ValueType> const& partition) const {
    if (partition.storedAsBdd()) {
        if (partition.hasChangedStates()) {
            return Signature<ValueType>(this->transitionMatrix.multiplyMatrix(partition.asBdd() && partition.changedStatesAsBdd(), columnVariables));
        } else {
            return Signature<ValueType>(this->transitionMatrix.multiplyMatrix(partition.asBdd(), columnVariables));
        }
    } else {
        if (partition.hasChangedStates()) {
            return Signature<ValueType>(this->transitionMatrix.multiplyMatrix(partition.asAdd() * partition.changedStatesAsAdd(), columnVariables));
        } else {
            return Signature<ValueType>(this->transitionMatrix.multiplyMatrix(partition.asAdd(), columnVariables));
        }
    }
}

template<typename ValueType>
Signature<ValueType> SignatureComputer<ValueType>::getQualitativeSignature(Partition<ValueType> const& partition) const {
    if (!transitionMatrix01) {
        if (this->transitionMatrix.getDdType() == storm::dd::DdType::Sylvan || this->ensureQualitative) {
            this->transitionMatrix01 = this->transitionMatrix.notZero();
        } else {
            this->transitionMatrix01 = this->transitionMatrix.notZero().template toAdd<ValueType>();
        }
    }

    if (partition.storedAsBdd()) {
        return this->getQualitativeTransitionMatrixAsBdd().andExists(partition.asBdd(), columnVariables).template toAdd<ValueType>();
    } else {
        if (this->qualitativeTransitionMatrixIsBdd()) {
            return Signature<ValueType>(
                this->getQualitativeTransitionMatrixAsBdd().andExists(partition.asAdd().toBdd(), columnVariables).template toAdd<ValueType>());
        } else {
            return Signature<ValueType>(this->getQualitativeTransitionMatrixAsAdd().multiplyMatrix(partition.asAdd(), columnVariables));
        }
    }
}

template<typename ValueType>
bool SignatureComputer<ValueType>::qualitativeTransitionMatrixIsBdd() const {
    return transitionMatrix01.get().which() == 0;
}

template<typename ValueType>
storm::dd::Bdd const& SignatureComputer<ValueType>::getQualitativeTransitionMatrixAsBdd() const {
    STORM_LOG_ASSERT(this->transitionMatrix01, "Missing qualitative transition matrix.");
    return boost::get<storm::dd::Bdd>(this->transitionMatrix01.get());
}

template<typename ValueType>
storm::dd::Add<ValueType> const& SignatureComputer<ValueType>::getQualitativeTransitionMatrixAsAdd() const {
    STORM_LOG_ASSERT(this->transitionMatrix01, "Missing qualitative transition matrix.");
    return boost::get<storm::dd::Add<ValueType>>(this->transitionMatrix01.get());
}

template class SignatureIterator<double>;
template class SignatureIterator<storm::RationalNumber>;
template class SignatureIterator<storm::RationalFunction>;

template class SignatureComputer<double>;
template class SignatureComputer<storm::RationalNumber>;
template class SignatureComputer<storm::RationalFunction>;
}  // namespace bisimulation
}  // namespace dd
}  // namespace storm
