#include "storm-gamebased-ar/abstraction/QualitativeResult.h"

#include "storm-gamebased-ar/abstraction/ExplicitQualitativeResult.h"
#include "storm-gamebased-ar/abstraction/SymbolicQualitativeResult.h"

namespace storm::gbar {
namespace abstraction {

bool QualitativeResult::isSymbolic() const {
    return false;
}

bool QualitativeResult::isExplicit() const {
    return false;
}

SymbolicQualitativeResult& QualitativeResult::asSymbolicQualitativeResult() {
    return static_cast<SymbolicQualitativeResult&>(*this);
}

SymbolicQualitativeResult const& QualitativeResult::asSymbolicQualitativeResult() const {
    return static_cast<SymbolicQualitativeResult const&>(*this);
}

ExplicitQualitativeResult& QualitativeResult::asExplicitQualitativeResult() {
    return static_cast<ExplicitQualitativeResult&>(*this);
}

ExplicitQualitativeResult const& QualitativeResult::asExplicitQualitativeResult() const {
    return static_cast<ExplicitQualitativeResult const&>(*this);
}

}  // namespace abstraction
}  // namespace storm::gbar
