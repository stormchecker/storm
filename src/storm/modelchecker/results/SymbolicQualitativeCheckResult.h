#pragma once

#include "storm/dd/Bdd.h"
#include "storm/modelchecker/results/QualitativeCheckResult.h"

namespace storm {
namespace modelchecker {
class SymbolicQualitativeCheckResult : public QualitativeCheckResult {
   public:
    SymbolicQualitativeCheckResult() = default;
    SymbolicQualitativeCheckResult(storm::dd::Bdd const& reachableStates, storm::dd::Bdd const& truthValues);
    SymbolicQualitativeCheckResult(storm::dd::Bdd const& reachableStates, storm::dd::Bdd const& states, storm::dd::Bdd const& truthValues);

    SymbolicQualitativeCheckResult(SymbolicQualitativeCheckResult const& other) = default;
    SymbolicQualitativeCheckResult& operator=(SymbolicQualitativeCheckResult const& other) = default;
    SymbolicQualitativeCheckResult(SymbolicQualitativeCheckResult&& other) = default;
    SymbolicQualitativeCheckResult& operator=(SymbolicQualitativeCheckResult&& other) = default;

    virtual std::unique_ptr<CheckResult> clone() const override;

    virtual bool isSymbolic() const override;
    virtual bool isResultForAllStates() const override;

    virtual bool isSymbolicQualitativeCheckResult() const override;

    virtual QualitativeCheckResult& operator&=(QualitativeCheckResult const& other) override;
    virtual QualitativeCheckResult& operator|=(QualitativeCheckResult const& other) override;
    virtual void complement() override;

    virtual bool existsTrue() const override;
    virtual bool forallTrue() const override;
    virtual uint64_t count() const override;

    storm::dd::Bdd const& getTruthValuesVector() const;
    storm::dd::Bdd const& getStates() const;
    storm::dd::Bdd const& getReachableStates() const;

    virtual std::ostream& writeToStream(std::ostream& out) const override;

    virtual void filter(QualitativeCheckResult const& filter) override;

   private:
    // The set of all reachable states.
    storm::dd::Bdd reachableStates;

    // The set of states for which this check result contains values.
    storm::dd::Bdd states;

    // The values of the qualitative check result.
    storm::dd::Bdd truthValues;
};
}  // namespace modelchecker
}  // namespace storm
