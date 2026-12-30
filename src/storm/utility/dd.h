#pragma once

#include <cstdint>
#include <set>
#include <vector>

#include "storm/dd/DdType.h"
#include "storm/solver/OptimizationDirection.h"

namespace storm {
namespace expressions {
class Variable;
}
namespace dd {
template<storm::dd::DdType Type>
class DdManager;

template<storm::dd::DdType Type>
class Bdd;

template<storm::dd::DdType Type, typename ValueType>
class Add;
}  // namespace dd

namespace utility {
namespace dd {

template<storm::dd::DdType Type>
std::pair<storm::dd::Bdd<Type>, uint64_t> computeReachableStates(storm::dd::Bdd<Type> const& initialStates, storm::dd::Bdd<Type> const& transitions,
                                                                 std::set<storm::expressions::Variable> const& rowMetaVariables,
                                                                 std::set<storm::expressions::Variable> const& columnMetaVariables);

template<storm::dd::DdType Type>
storm::dd::Bdd<Type> computeBackwardsReachableStates(storm::dd::Bdd<Type> const& initialStates, storm::dd::Bdd<Type> const& constraintStates,
                                                     storm::dd::Bdd<Type> const& transitions, std::set<storm::expressions::Variable> const& rowMetaVariables,
                                                     std::set<storm::expressions::Variable> const& columnMetaVariables);

template<storm::dd::DdType Type>
storm::dd::Bdd<Type> getRowColumnDiagonal(storm::dd::DdManager<Type> const& ddManager,
                                          std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs);

/*!
 * Replaces the values of the given choices such that an optimum over the choice variables in the given direction never picks them: the new value is worse than
 * the values of all other choices of the same row. It is infinite if the value type has an infinity, and a finite value if not. Every row must have a choice
 * that is not excluded, as the new value is the optimum of the row otherwise.
 */
template<storm::dd::DdType Type, typename ValueType>
storm::dd::Add<Type, ValueType> excludeChoices(storm::solver::OptimizationDirection const& direction, storm::dd::Bdd<Type> const& excludedChoices,
                                               std::set<storm::expressions::Variable> const& choiceVariables,
                                               storm::dd::Add<Type, ValueType> const& choiceValues);

}  // namespace dd
}  // namespace utility
}  // namespace storm
