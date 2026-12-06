#include "storm/modelchecker/results/CheckResult.h"

#include "storm/adapters/IntervalAdapter.h"
#include "storm/adapters/RationalFunctionAdapter.h"

#include "storm/modelchecker/results/ExplicitCertificateCheckResult.h"
#include "storm/modelchecker/results/ExplicitParetoCurveCheckResult.h"
#include "storm/modelchecker/results/ExplicitQualitativeCheckResult.h"
#include "storm/modelchecker/results/ExplicitQuantitativeCheckResult.h"
#include "storm/modelchecker/results/HybridQuantitativeCheckResult.h"
#include "storm/modelchecker/results/LexicographicCheckResult.h"
#include "storm/modelchecker/results/SymbolicParetoCurveCheckResult.h"
#include "storm/modelchecker/results/SymbolicQualitativeCheckResult.h"
#include "storm/modelchecker/results/SymbolicQuantitativeCheckResult.h"

namespace storm {
namespace modelchecker {
bool CheckResult::isExplicit() const {
    return false;
}

bool CheckResult::isSymbolic() const {
    return false;
}

bool CheckResult::isHybrid() const {
    return false;
}

bool CheckResult::isQuantitative() const {
    return false;
}

bool CheckResult::isQualitative() const {
    return false;
}

bool CheckResult::isParetoCurveCheckResult() const {
    return false;
}

bool CheckResult::isLexicographicCheckResult() const {
    return false;
}

bool CheckResult::isResultForAllStates() const {
    return false;
}

std::ostream& operator<<(std::ostream& out, CheckResult const& checkResult) {
    checkResult.writeToStream(out);
    return out;
}

bool CheckResult::isExplicitQualitativeCheckResult() const {
    return false;
}

bool CheckResult::isExplicitQuantitativeCheckResult() const {
    return false;
}

bool CheckResult::isExplicitParetoCurveCheckResult() const {
    return false;
}

bool CheckResult::isExplicitCertificateCheckResult() const {
    return false;
}

bool CheckResult::isSymbolicQualitativeCheckResult() const {
    return false;
}

bool CheckResult::isSymbolicQuantitativeCheckResult() const {
    return false;
}

bool CheckResult::isSymbolicParetoCurveCheckResult() const {
    return false;
}

bool CheckResult::isHybridQuantitativeCheckResult() const {
    return false;
}

template<typename ValueType>
ExplicitQualitativeCheckResult<ValueType>& CheckResult::asExplicitQualitativeCheckResult() {
    STORM_LOG_THROW(this->hasValueType<ValueType>(), storm::exceptions::InvalidOperationException, "Unexpected value type in check result.");
    return dynamic_cast<ExplicitQualitativeCheckResult<ValueType>&>(*this);
}

template<typename ValueType>
ExplicitQualitativeCheckResult<ValueType> const& CheckResult::asExplicitQualitativeCheckResult() const {
    STORM_LOG_THROW(this->hasValueType<ValueType>(), storm::exceptions::InvalidOperationException, "Unexpected value type in check result.");
    return dynamic_cast<ExplicitQualitativeCheckResult<ValueType> const&>(*this);
}

template<typename ValueType>
ExplicitQuantitativeCheckResult<ValueType>& CheckResult::asExplicitQuantitativeCheckResult() {
    STORM_LOG_THROW(this->hasValueType<ValueType>(), storm::exceptions::InvalidOperationException, "Unexpected value type in check result.");
    return dynamic_cast<ExplicitQuantitativeCheckResult<ValueType>&>(*this);
}

template<typename ValueType>
ExplicitQuantitativeCheckResult<ValueType> const& CheckResult::asExplicitQuantitativeCheckResult() const {
    STORM_LOG_THROW(this->hasValueType<ValueType>(), storm::exceptions::InvalidOperationException, "Unexpected value type in check result.");
    return dynamic_cast<ExplicitQuantitativeCheckResult<ValueType> const&>(*this);
}

template<typename ValueType>
ExplicitParetoCurveCheckResult<ValueType>& CheckResult::asExplicitParetoCurveCheckResult() {
    return dynamic_cast<ExplicitParetoCurveCheckResult<ValueType>&>(*this);
}

template<typename ValueType>
ExplicitParetoCurveCheckResult<ValueType> const& CheckResult::asExplicitParetoCurveCheckResult() const {
    return dynamic_cast<ExplicitParetoCurveCheckResult<ValueType> const&>(*this);
}

template<typename ValueType>
ExplicitCertificateCheckResult<ValueType>& CheckResult::asExplicitCertificateCheckResult() {
    return dynamic_cast<ExplicitCertificateCheckResult<ValueType>&>(*this);
}

template<typename ValueType>
ExplicitCertificateCheckResult<ValueType> const& CheckResult::asExplicitCertificateCheckResult() const {
    return dynamic_cast<ExplicitCertificateCheckResult<ValueType> const&>(*this);
}

template<typename ValueType>
LexicographicCheckResult<ValueType>& CheckResult::asLexicographicCheckResult() {
    return dynamic_cast<LexicographicCheckResult<ValueType>&>(*this);
}

template<typename ValueType>
LexicographicCheckResult<ValueType> const& CheckResult::asLexicographicCheckResult() const {
    return dynamic_cast<LexicographicCheckResult<ValueType> const&>(*this);
}

QualitativeCheckResult& CheckResult::asQualitativeCheckResult() {
    return dynamic_cast<QualitativeCheckResult&>(*this);
}

QualitativeCheckResult const& CheckResult::asQualitativeCheckResult() const {
    return dynamic_cast<QualitativeCheckResult const&>(*this);
}

template<typename ValueType>
QuantitativeCheckResult<ValueType>& CheckResult::asQuantitativeCheckResult() {
    STORM_LOG_THROW(this->hasValueType<ValueType>(), storm::exceptions::InvalidOperationException, "Unexpected value type in check result.");
    return static_cast<QuantitativeCheckResult<ValueType>&>(*this);
}

template<typename ValueType>
QuantitativeCheckResult<ValueType> const& CheckResult::asQuantitativeCheckResult() const {
    STORM_LOG_THROW(this->hasValueType<ValueType>(), storm::exceptions::InvalidOperationException, "Unexpected value type in check result.");
    return static_cast<QuantitativeCheckResult<ValueType> const&>(*this);
}

SymbolicQualitativeCheckResult& CheckResult::asSymbolicQualitativeCheckResult() {
    return dynamic_cast<SymbolicQualitativeCheckResult&>(*this);
}

SymbolicQualitativeCheckResult const& CheckResult::asSymbolicQualitativeCheckResult() const {
    return dynamic_cast<SymbolicQualitativeCheckResult const&>(*this);
}

template<typename ValueType>
SymbolicQuantitativeCheckResult<ValueType>& CheckResult::asSymbolicQuantitativeCheckResult() {
    return dynamic_cast<SymbolicQuantitativeCheckResult<ValueType>&>(*this);
}

template<typename ValueType>
SymbolicQuantitativeCheckResult<ValueType> const& CheckResult::asSymbolicQuantitativeCheckResult() const {
    return dynamic_cast<SymbolicQuantitativeCheckResult<ValueType> const&>(*this);
}

template<typename ValueType>
HybridQuantitativeCheckResult<ValueType>& CheckResult::asHybridQuantitativeCheckResult() {
    return dynamic_cast<HybridQuantitativeCheckResult<ValueType>&>(*this);
}

template<typename ValueType>
HybridQuantitativeCheckResult<ValueType> const& CheckResult::asHybridQuantitativeCheckResult() const {
    return dynamic_cast<HybridQuantitativeCheckResult<ValueType> const&>(*this);
}

template<typename ValueType>
SymbolicParetoCurveCheckResult<ValueType>& CheckResult::asSymbolicParetoCurveCheckResult() {
    return dynamic_cast<SymbolicParetoCurveCheckResult<ValueType>&>(*this);
}

template<typename ValueType>
SymbolicParetoCurveCheckResult<ValueType> const& CheckResult::asSymbolicParetoCurveCheckResult() const {
    return dynamic_cast<SymbolicParetoCurveCheckResult<ValueType> const&>(*this);
}

bool CheckResult::hasScheduler() const {
    return false;
}

bool CheckResult::hasValueType(std::type_info const& t) const {
    return false;
}

// Explicitly instantiate the template functions.
template QuantitativeCheckResult<double>& CheckResult::asQuantitativeCheckResult();
template QuantitativeCheckResult<double> const& CheckResult::asQuantitativeCheckResult() const;

template ExplicitQuantitativeCheckResult<double>& CheckResult::asExplicitQuantitativeCheckResult();
template ExplicitQuantitativeCheckResult<double> const& CheckResult::asExplicitQuantitativeCheckResult() const;
template ExplicitQualitativeCheckResult<double>& CheckResult::asExplicitQualitativeCheckResult();
template ExplicitQualitativeCheckResult<double> const& CheckResult::asExplicitQualitativeCheckResult() const;
template ExplicitParetoCurveCheckResult<double>& CheckResult::asExplicitParetoCurveCheckResult();
template ExplicitParetoCurveCheckResult<double> const& CheckResult::asExplicitParetoCurveCheckResult() const;
template ExplicitCertificateCheckResult<double>& CheckResult::asExplicitCertificateCheckResult();
template ExplicitCertificateCheckResult<double> const& CheckResult::asExplicitCertificateCheckResult() const;
template LexicographicCheckResult<double>& CheckResult::asLexicographicCheckResult();
template LexicographicCheckResult<double> const& CheckResult::asLexicographicCheckResult() const;

template SymbolicQuantitativeCheckResult<double>& CheckResult::asSymbolicQuantitativeCheckResult();
template SymbolicQuantitativeCheckResult<double> const& CheckResult::asSymbolicQuantitativeCheckResult() const;
template SymbolicParetoCurveCheckResult<double>& CheckResult::asSymbolicParetoCurveCheckResult();
template SymbolicParetoCurveCheckResult<double> const& CheckResult::asSymbolicParetoCurveCheckResult() const;
template HybridQuantitativeCheckResult<double>& CheckResult::asHybridQuantitativeCheckResult();
template HybridQuantitativeCheckResult<double> const& CheckResult::asHybridQuantitativeCheckResult() const;

template SymbolicQuantitativeCheckResult<storm::RationalNumber>& CheckResult::asSymbolicQuantitativeCheckResult();
template SymbolicQuantitativeCheckResult<storm::RationalNumber> const& CheckResult::asSymbolicQuantitativeCheckResult() const;
template SymbolicQuantitativeCheckResult<storm::RationalFunction>& CheckResult::asSymbolicQuantitativeCheckResult();
template SymbolicQuantitativeCheckResult<storm::RationalFunction> const& CheckResult::asSymbolicQuantitativeCheckResult() const;

template QuantitativeCheckResult<storm::RationalNumber>& CheckResult::asQuantitativeCheckResult();
template QuantitativeCheckResult<storm::RationalNumber> const& CheckResult::asQuantitativeCheckResult() const;

template ExplicitQuantitativeCheckResult<storm::RationalNumber>& CheckResult::asExplicitQuantitativeCheckResult();
template ExplicitQuantitativeCheckResult<storm::RationalNumber> const& CheckResult::asExplicitQuantitativeCheckResult() const;
template ExplicitQualitativeCheckResult<storm::RationalNumber>& CheckResult::asExplicitQualitativeCheckResult();
template ExplicitQualitativeCheckResult<storm::RationalNumber> const& CheckResult::asExplicitQualitativeCheckResult() const;

template QuantitativeCheckResult<storm::RationalFunction>& CheckResult::asQuantitativeCheckResult();
template QuantitativeCheckResult<storm::RationalFunction> const& CheckResult::asQuantitativeCheckResult() const;

template ExplicitQuantitativeCheckResult<storm::RationalFunction>& CheckResult::asExplicitQuantitativeCheckResult();
template ExplicitQuantitativeCheckResult<storm::RationalFunction> const& CheckResult::asExplicitQuantitativeCheckResult() const;

template ExplicitQualitativeCheckResult<storm::RationalFunction>& CheckResult::asExplicitQualitativeCheckResult();
template ExplicitQualitativeCheckResult<storm::RationalFunction> const& CheckResult::asExplicitQualitativeCheckResult() const;

template ExplicitParetoCurveCheckResult<storm::RationalNumber>& CheckResult::asExplicitParetoCurveCheckResult();
template ExplicitParetoCurveCheckResult<storm::RationalNumber> const& CheckResult::asExplicitParetoCurveCheckResult() const;

template ExplicitCertificateCheckResult<storm::RationalNumber>& CheckResult::asExplicitCertificateCheckResult();
template ExplicitCertificateCheckResult<storm::RationalNumber> const& CheckResult::asExplicitCertificateCheckResult() const;

template LexicographicCheckResult<storm::RationalNumber>& CheckResult::asLexicographicCheckResult();
template LexicographicCheckResult<storm::RationalNumber> const& CheckResult::asLexicographicCheckResult() const;

// Instantiation for storm::Interval (carl::Interval<double>)
template ExplicitQualitativeCheckResult<storm::Interval>& CheckResult::asExplicitQualitativeCheckResult();
template ExplicitQualitativeCheckResult<storm::Interval> const& CheckResult::asExplicitQualitativeCheckResult() const;

}  // namespace modelchecker
}  // namespace storm
