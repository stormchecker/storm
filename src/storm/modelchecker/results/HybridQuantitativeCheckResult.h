#pragma once

#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/Odd.h"
#include "storm/modelchecker/results/QuantitativeCheckResult.h"

namespace storm {
namespace modelchecker {
template<typename ValueType = double>
class HybridQuantitativeCheckResult : public QuantitativeCheckResult<ValueType> {
   public:
    using ExtendedValueType = typename QuantitativeCheckResult<ValueType>::ExtendedValueType;

    HybridQuantitativeCheckResult() = default;
    HybridQuantitativeCheckResult(storm::dd::Bdd const& reachableStates, storm::dd::Bdd const& symbolicStates, storm::dd::Add<ValueType> const& symbolicValues,
                                  storm::dd::Bdd const& explicitStates, storm::dd::Odd const& odd, std::vector<ValueType> const& explicitValues);

    HybridQuantitativeCheckResult(HybridQuantitativeCheckResult const& other) = default;
    HybridQuantitativeCheckResult& operator=(HybridQuantitativeCheckResult const& other) = default;
    HybridQuantitativeCheckResult(HybridQuantitativeCheckResult&& other) = default;
    HybridQuantitativeCheckResult& operator=(HybridQuantitativeCheckResult&& other) = default;

    virtual std::unique_ptr<CheckResult> clone() const override;

    virtual std::unique_ptr<CheckResult> compareAgainstBound(storm::logic::ComparisonType comparisonType, ValueType const& bound) const override;

    std::unique_ptr<CheckResult> toExplicitQuantitativeCheckResult() const;

    virtual bool isHybrid() const override;
    virtual bool isResultForAllStates() const override;

    virtual bool isHybridQuantitativeCheckResult() const override;

    storm::dd::Bdd const& getSymbolicStates() const;

    storm::dd::Add<ValueType> const& getSymbolicValueVector() const;

    storm::dd::Bdd const& getExplicitStates() const;

    storm::dd::Odd const& getOdd() const;

    std::vector<ValueType> const& getExplicitValueVector() const;

    virtual std::ostream& writeToStream(std::ostream& out) const override;

    virtual void filter(QualitativeCheckResult const& filter) override;

    virtual ExtendedValueType getMin() const override;

    virtual ExtendedValueType getMax() const override;

    virtual ExtendedValueType sum() const override;

    virtual ExtendedValueType average() const override;

    virtual void oneMinus() override;

   private:
    bool hasValueType(std::type_info const& t) const override {
        return t == typeid(ValueType);
    }

    // The set of all reachable states.
    storm::dd::Bdd reachableStates;

    // The set of all states whose result is stored symbolically.
    storm::dd::Bdd symbolicStates;

    // The symbolic value vector.
    storm::dd::Add<ValueType> symbolicValues;

    // The set of all states whose result is stored explicitly.
    storm::dd::Bdd explicitStates;

    // The ODD that enables translation of the explicit values to a symbolic format.
    storm::dd::Odd odd;

    // The explicit value vector.
    std::vector<ValueType> explicitValues;
};
}  // namespace modelchecker
}  // namespace storm
