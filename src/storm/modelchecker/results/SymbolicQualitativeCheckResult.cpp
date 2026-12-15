#include "storm/modelchecker/results/SymbolicQualitativeCheckResult.h"

#include "storm/exceptions/InvalidOperationException.h"
#include "storm/utility/macros.h"

#include "storm/dd/sylvan/InternalSylvanBdd.h"

#include "storm/exceptions/NotImplementedException.h"

namespace storm {
namespace modelchecker {
SymbolicQualitativeCheckResult::SymbolicQualitativeCheckResult(storm::dd::Bdd const& reachableStates, storm::dd::Bdd const& truthValues)
    : reachableStates(reachableStates), states(reachableStates), truthValues(truthValues) {
    // Intentionally left empty.
}

SymbolicQualitativeCheckResult::SymbolicQualitativeCheckResult(storm::dd::Bdd const& reachableStates, storm::dd::Bdd const& states,
                                                               storm::dd::Bdd const& truthValues)
    : reachableStates(reachableStates), states(states), truthValues(truthValues) {
    // Intentionally left empty.
}

std::unique_ptr<CheckResult> SymbolicQualitativeCheckResult::clone() const {
    return std::make_unique<SymbolicQualitativeCheckResult>(this->reachableStates, this->states, this->truthValues);
}

bool SymbolicQualitativeCheckResult::isSymbolic() const {
    return true;
}

bool SymbolicQualitativeCheckResult::isResultForAllStates() const {
    return reachableStates == states;
}

bool SymbolicQualitativeCheckResult::isSymbolicQualitativeCheckResult() const {
    return true;
}

QualitativeCheckResult& SymbolicQualitativeCheckResult::operator&=(QualitativeCheckResult const& other) {
    STORM_LOG_THROW(other.isSymbolicQualitativeCheckResult(), storm::exceptions::InvalidOperationException,
                    "Cannot perform logical 'and' on check results of incompatible type.");
    this->truthValues &= other.asSymbolicQualitativeCheckResult().getTruthValuesVector();
    return *this;
}

QualitativeCheckResult& SymbolicQualitativeCheckResult::operator|=(QualitativeCheckResult const& other) {
    STORM_LOG_THROW(other.isSymbolicQualitativeCheckResult(), storm::exceptions::InvalidOperationException,
                    "Cannot perform logical 'and' on check results of incompatible type.");
    this->truthValues |= other.asSymbolicQualitativeCheckResult().getTruthValuesVector();
    return *this;
}

void SymbolicQualitativeCheckResult::complement() {
    this->truthValues = !this->truthValues && reachableStates;
}

storm::dd::Bdd const& SymbolicQualitativeCheckResult::getTruthValuesVector() const {
    return this->truthValues;
}

storm::dd::Bdd const& SymbolicQualitativeCheckResult::getStates() const {
    return states;
}

storm::dd::Bdd const& SymbolicQualitativeCheckResult::getReachableStates() const {
    return reachableStates;
}

bool SymbolicQualitativeCheckResult::existsTrue() const {
    return !this->truthValues.isZero();
}

bool SymbolicQualitativeCheckResult::forallTrue() const {
    return this->truthValues == this->states;
}

uint64_t SymbolicQualitativeCheckResult::count() const {
    return this->truthValues.getNonZeroCount();
}

std::ostream& SymbolicQualitativeCheckResult::writeToStream(std::ostream& out) const {
    if (states.getNonZeroCount() == 1) {
        if (truthValues.isZero()) {
            out << "false";
        } else {
            out << "true";
        }
    } else if (states == truthValues) {
        out << "{true}\n";
    } else {
        if (truthValues.isZero()) {
            out << "{false}\n";
        } else {
            out << "{true, false}\n";
        }
    }
    return out;
}

void SymbolicQualitativeCheckResult::filter(QualitativeCheckResult const& filter) {
    STORM_LOG_THROW(filter.isSymbolicQualitativeCheckResult(), storm::exceptions::InvalidOperationException,
                    "Cannot filter symbolic check result with non-symbolic filter.");
    this->states &= filter.asSymbolicQualitativeCheckResult().getTruthValuesVector();
    this->truthValues &= filter.asSymbolicQualitativeCheckResult().getTruthValuesVector();
    this->states &= filter.asSymbolicQualitativeCheckResult().getTruthValuesVector();
}
}  // namespace modelchecker
}  // namespace storm
