#pragma once

#include <boost/optional.hpp>

#include "storm/transformer/bisimulation/dd/Partition.h"
#include "storm/transformer/bisimulation/dd/Signature.h"
#include "storm/transformer/bisimulation/dd/SignatureMode.h"

#include "storm/models/symbolic/Model.h"

namespace storm {
namespace dd {
namespace bisimulation {

template<typename ValueType>
class SignatureComputer;

template<typename ValueType>
class SignatureIterator {
   public:
    SignatureIterator(SignatureComputer<ValueType> const& signatureComputer, Partition<ValueType> const& partition);

    bool hasNext() const;

    Signature<ValueType> next();

   private:
    // The signature computer to use.
    SignatureComputer<ValueType> const& signatureComputer;

    // The current partition.
    Partition<ValueType> const& partition;

    // The position in the enumeration.
    uint64_t position;
};

template<typename ValueType>
class SignatureComputer {
   public:
    friend class SignatureIterator<ValueType>;

    SignatureComputer(storm::models::symbolic::Model<ValueType> const& model, SignatureMode const& mode = SignatureMode::Eager, bool ensureQualitative = false);
    SignatureComputer(storm::dd::Add<ValueType> const& transitionMatrix, std::set<storm::expressions::Variable> const& columnVariables,
                      SignatureMode const& mode = SignatureMode::Eager, bool ensureQualitative = false);
    SignatureComputer(storm::dd::Bdd const& qualitativeTransitionMatrix, std::set<storm::expressions::Variable> const& columnVariables,
                      SignatureMode const& mode = SignatureMode::Eager, bool ensureQualitative = false);
    SignatureComputer(storm::dd::Add<ValueType> const& transitionMatrix, boost::optional<storm::dd::Bdd> const& qualitativeTransitionMatrix,
                      std::set<storm::expressions::Variable> const& columnVariables, SignatureMode const& mode = SignatureMode::Eager,
                      bool ensureQualitative = false);

    void setSignatureMode(SignatureMode const& newMode);

    SignatureIterator<ValueType> compute(Partition<ValueType> const& partition);

    /// Methods to compute the signatures.
    Signature<ValueType> getFullSignature(Partition<ValueType> const& partition) const;
    Signature<ValueType> getQualitativeSignature(Partition<ValueType> const& partition) const;

   private:
    bool qualitativeTransitionMatrixIsBdd() const;
    storm::dd::Bdd const& getQualitativeTransitionMatrixAsBdd() const;
    storm::dd::Add<ValueType> const& getQualitativeTransitionMatrixAsAdd() const;

    SignatureMode const& getSignatureMode() const;

    /// The transition matrix to use for the signature computation.
    storm::dd::Add<ValueType> transitionMatrix;

    /// The set of variables from which to abstract when performing matrix-vector multiplication.
    std::set<storm::expressions::Variable> columnVariables;

    /// The mode to use for signature computation.
    SignatureMode mode;

    /// A flag indicating whether the qualitative signature needs to make sure that the result is in fact qualitative.
    bool ensureQualitative;

    /// Only used when using lazy signatures is enabled.
    mutable boost::optional<boost::variant<storm::dd::Bdd, storm::dd::Add<ValueType>>> transitionMatrix01;
};

}  // namespace bisimulation
}  // namespace dd
}  // namespace storm
