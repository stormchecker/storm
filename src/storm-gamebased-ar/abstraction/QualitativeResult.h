#pragma once

namespace storm::gbar {
namespace abstraction {

class SymbolicQualitativeResult;

class ExplicitQualitativeResult;

class QualitativeResult {
   public:
    virtual ~QualitativeResult() = default;

    virtual bool isSymbolic() const;
    virtual bool isExplicit() const;

    SymbolicQualitativeResult& asSymbolicQualitativeResult();
    SymbolicQualitativeResult const& asSymbolicQualitativeResult() const;

    ExplicitQualitativeResult& asExplicitQualitativeResult();
    ExplicitQualitativeResult const& asExplicitQualitativeResult() const;
};

}  // namespace abstraction
}  // namespace storm::gbar
