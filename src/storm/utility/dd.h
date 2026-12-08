#pragma once

#include <cstdint>
#include <set>
#include <vector>

namespace storm {
namespace expressions {
class Variable;
}
namespace dd {

class DdManager;

class Bdd;

template<typename ValueType>
class Add;
}  // namespace dd

namespace utility {
namespace dd {

std::pair<storm::dd::Bdd, uint64_t> computeReachableStates(storm::dd::Bdd const& initialStates, storm::dd::Bdd const& transitions,
                                                           std::set<storm::expressions::Variable> const& rowMetaVariables,
                                                           std::set<storm::expressions::Variable> const& columnMetaVariables);

storm::dd::Bdd computeBackwardsReachableStates(storm::dd::Bdd const& initialStates, storm::dd::Bdd const& constraintStates, storm::dd::Bdd const& transitions,
                                               std::set<storm::expressions::Variable> const& rowMetaVariables,
                                               std::set<storm::expressions::Variable> const& columnMetaVariables);

storm::dd::Bdd getRowColumnDiagonal(storm::dd::DdManager const& ddManager,
                                    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs);

}  // namespace dd
}  // namespace utility
}  // namespace storm
