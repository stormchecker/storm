#include "storm/utility/dd.h"

#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"

namespace storm {
namespace utility {
namespace dd {

std::pair<storm::dd::Bdd, uint64_t> computeReachableStates(storm::dd::Bdd const& initialStates, storm::dd::Bdd const& transitions,
                                                           std::set<storm::expressions::Variable> const& rowMetaVariables,
                                                           std::set<storm::expressions::Variable> const& columnMetaVariables) {
    STORM_LOG_TRACE("Computing reachable states: transition matrix BDD has " << transitions.getNodeCount() << " node(s) and " << transitions.getNonZeroCount()
                                                                             << " non-zero(s), " << initialStates.getNonZeroCount() << " initial states).");

    auto start = std::chrono::high_resolution_clock::now();
    storm::dd::Bdd reachableStates = initialStates;

    // Perform the BFS to discover all reachable states.
    bool changed = true;
    uint_fast64_t iteration = 0;
    do {
        changed = false;
        storm::dd::Bdd tmp = reachableStates.relationalProduct(transitions, rowMetaVariables, columnMetaVariables);
        storm::dd::Bdd newReachableStates = tmp && (!reachableStates);

        // Check whether new states were indeed discovered.
        if (!newReachableStates.isZero()) {
            changed = true;
        }

        reachableStates |= newReachableStates;

        ++iteration;
        STORM_LOG_TRACE("Iteration " << iteration << " of reachability computation completed: " << reachableStates.getNonZeroCount()
                                     << " reachable states found.");
    } while (changed);

    auto end = std::chrono::high_resolution_clock::now();
    STORM_LOG_TRACE("Reachability computation completed in " << iteration << " iterations ("
                                                             << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count() << "ms).");

    return {reachableStates, iteration};
}

storm::dd::Bdd computeBackwardsReachableStates(storm::dd::Bdd const& initialStates, storm::dd::Bdd const& constraintStates, storm::dd::Bdd const& transitions,
                                               std::set<storm::expressions::Variable> const& rowMetaVariables,
                                               std::set<storm::expressions::Variable> const& columnMetaVariables) {
    STORM_LOG_TRACE("Computing backwards reachable states: transition matrix BDD has "
                    << transitions.getNodeCount() << " node(s) and " << transitions.getNonZeroCount() << " non-zero(s), " << initialStates.getNonZeroCount()
                    << " initial states).");

    auto start = std::chrono::high_resolution_clock::now();
    storm::dd::Bdd reachableStates = initialStates;

    // Perform the BFS to discover all reachable states.
    bool changed = true;
    uint_fast64_t iteration = 0;
    do {
        changed = false;
        storm::dd::Bdd tmp = reachableStates.inverseRelationalProduct(transitions, rowMetaVariables, columnMetaVariables);
        storm::dd::Bdd newReachableStates = tmp && (!reachableStates) && constraintStates;

        // Check whether new states were indeed discovered.
        if (!newReachableStates.isZero()) {
            changed = true;
        }

        reachableStates |= newReachableStates;

        ++iteration;
        STORM_LOG_TRACE("Iteration " << iteration << " of (backward) reachability computation completed: " << reachableStates.getNonZeroCount()
                                     << " reachable states found.");
    } while (changed);

    auto end = std::chrono::high_resolution_clock::now();
    STORM_LOG_TRACE("Backward reachability computation completed in " << iteration << " iterations ("
                                                                      << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count() << "ms).");

    return reachableStates;
}

storm::dd::Bdd getRowColumnDiagonal(storm::dd::DdManager const& ddManager,
                                    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& rowColumnMetaVariablePairs) {
    return ddManager.getIdentity(rowColumnMetaVariablePairs, false);
}

}  // namespace dd
}  // namespace utility
}  // namespace storm
