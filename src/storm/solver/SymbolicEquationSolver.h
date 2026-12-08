#pragma once

#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"

namespace storm {
namespace solver {

template<typename ValueType = double>
class SymbolicEquationSolver {
   public:
    SymbolicEquationSolver() = default;
    SymbolicEquationSolver(storm::dd::Bdd const& allRows);
    virtual ~SymbolicEquationSolver() = default;

    virtual void setLowerBounds(storm::dd::Add<ValueType> const& lowerBounds);
    virtual void setLowerBound(ValueType const& lowerBound);
    virtual void setUpperBounds(storm::dd::Add<ValueType> const& upperBounds);
    virtual void setUpperBound(ValueType const& lowerBound);
    virtual void setBounds(ValueType const& lowerBound, ValueType const& upperBound);
    virtual void setBounds(storm::dd::Add<ValueType> const& lowerBounds, storm::dd::Add<ValueType> const& upperBounds);

    bool hasLowerBound() const;
    ValueType const& getLowerBound() const;
    bool hasLowerBounds() const;
    storm::dd::Add<ValueType> const& getLowerBounds() const;
    bool hasUpperBound() const;
    ValueType const& getUpperBound() const;
    bool hasUpperBounds() const;
    storm::dd::Add<ValueType> const& getUpperBounds() const;

    /*!
     * Retrieves a vector of lower bounds for all values (if any lower bounds are known).
     */
    storm::dd::Add<ValueType> getLowerBoundsVector() const;

    /*!
     * Retrieves a vector of upper bounds for all values (if any lower bounds are known).
     */
    storm::dd::Add<ValueType> getUpperBoundsVector() const;

   protected:
    storm::dd::DdManager& getDdManager() const;

    void setAllRows(storm::dd::Bdd const& allRows);
    storm::dd::Bdd const& getAllRows() const;

    // The relevant rows to this equation solver.
    storm::dd::Bdd allRows;

   private:
    // Lower bounds (if given).
    boost::optional<storm::dd::Add<ValueType>> lowerBounds;
    boost::optional<ValueType> lowerBound;

    // Upper bounds (if given).
    boost::optional<storm::dd::Add<ValueType>> upperBounds;
    boost::optional<ValueType> upperBound;
};

}  // namespace solver
}  // namespace storm
