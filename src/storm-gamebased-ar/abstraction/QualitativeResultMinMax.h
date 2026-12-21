#pragma once

namespace storm::gbar {
namespace abstraction {

class SymbolicQualitativeResultMinMax;

class QualitativeResultMinMax {
   public:
    virtual ~QualitativeResultMinMax() = default;

    virtual bool isSymbolic() const;
    virtual bool isExplicit() const;

    SymbolicQualitativeResultMinMax const& asSymbolicQualitativeResultMinMax() const;

    SymbolicQualitativeResultMinMax& asSymbolicQualitativeResultMinMax();
};

}  // namespace abstraction
}  // namespace storm::gbar
