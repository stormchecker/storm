#pragma once

#include "storm/dd/Add.h"
#include "storm/modelchecker/results/QuantitativeCheckResult.h"

namespace storm {
namespace modelchecker {
// fwd

class SymbolicQualitativeCheckResult;

template<typename ValueType = double>
class SymbolicQuantitativeCheckResult : public QuantitativeCheckResult<ValueType> {
   public:
    using ExtendedValueType = typename QuantitativeCheckResult<ValueType>::ExtendedValueType;

    SymbolicQuantitativeCheckResult() = default;
    SymbolicQuantitativeCheckResult(storm::dd::Bdd const& reachableStates, storm::dd::Add<ValueType> const& values);
    SymbolicQuantitativeCheckResult(storm::dd::Bdd const& reachableStates, storm::dd::Bdd const& states, storm::dd::Add<ValueType> const& values);

    SymbolicQuantitativeCheckResult(SymbolicQuantitativeCheckResult const& other) = default;
    SymbolicQuantitativeCheckResult& operator=(SymbolicQuantitativeCheckResult const& other) = default;
    SymbolicQuantitativeCheckResult(SymbolicQuantitativeCheckResult&& other) = default;
    SymbolicQuantitativeCheckResult& operator=(SymbolicQuantitativeCheckResult&& other) = default;
    SymbolicQuantitativeCheckResult(SymbolicQualitativeCheckResult const& other);

    virtual std::unique_ptr<CheckResult> clone() const override;

    virtual std::unique_ptr<CheckResult> compareAgainstBound(storm::logic::ComparisonType comparisonType, ValueType const& bound) const override;

    virtual bool isSymbolic() const override;
    virtual bool isResultForAllStates() const override;

    virtual bool isSymbolicQuantitativeCheckResult() const override;

    storm::dd::Add<ValueType> const& getValueVector() const;
    storm::dd::Bdd const& getStates() const;
    storm::dd::Bdd const& getReachableStates() const;

    virtual std::ostream& writeToStream(std::ostream& out) const override;

    virtual void filter(QualitativeCheckResult const& filter) override;

    virtual ExtendedValueType getMin() const override;
    virtual ExtendedValueType getMax() const override;

    virtual ExtendedValueType average() const override;
    virtual ExtendedValueType sum() const override;

    virtual void oneMinus() override;

   private:
    bool hasValueType(std::type_info const& t) const override {
        return t == typeid(ValueType);
    }

    // The set of all reachable states.
    storm::dd::Bdd reachableStates;

    // The set of states for which this check result contains values.
    storm::dd::Bdd states;

    // The values of the quantitative check result.
    storm::dd::Add<ValueType> values;
};
}  // namespace modelchecker
}  // namespace storm
