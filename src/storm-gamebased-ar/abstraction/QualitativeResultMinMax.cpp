#include "storm-gamebased-ar/abstraction/QualitativeResultMinMax.h"

#include "storm-gamebased-ar/abstraction/SymbolicQualitativeResultMinMax.h"

namespace storm::gbar {
namespace abstraction {

bool QualitativeResultMinMax::isSymbolic() const {
    return false;
}

bool QualitativeResultMinMax::isExplicit() const {
    return false;
}

SymbolicQualitativeResultMinMax const& QualitativeResultMinMax::asSymbolicQualitativeResultMinMax() const {
    return static_cast<SymbolicQualitativeResultMinMax const&>(*this);
}

SymbolicQualitativeResultMinMax& QualitativeResultMinMax::asSymbolicQualitativeResultMinMax() {
    return static_cast<SymbolicQualitativeResultMinMax&>(*this);
}

}  // namespace abstraction
}  // namespace storm::gbar
