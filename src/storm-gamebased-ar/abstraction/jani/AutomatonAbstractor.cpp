#include "storm-gamebased-ar/abstraction/jani/AutomatonAbstractor.h"

#include "storm-gamebased-ar/abstraction/AbstractionInformation.h"
#include "storm-gamebased-ar/abstraction/BottomStateResult.h"
#include "storm-gamebased-ar/abstraction/GameBddResult.h"
#include "storm/adapters/RationalNumberAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/DdManager.h"
#include "storm/languages/jani/Automaton.h"
#include "storm/languages/jani/Edge.h"
#include "storm/utility/macros.h"

namespace storm::gbar {
namespace abstraction {
namespace jani {

template<typename ValueType>
AutomatonAbstractor<ValueType>::AutomatonAbstractor(storm::jani::Automaton const& automaton, AbstractionInformation& abstractionInformation,
                                                    std::shared_ptr<storm::utility::solver::SmtSolverFactory> const& smtSolverFactory, bool useDecomposition,
                                                    bool addPredicatesForValidBlocks, bool debug)
    : smtSolverFactory(smtSolverFactory), abstractionInformation(abstractionInformation), edges(), automaton(automaton) {
    // For each concrete command, we create an abstract counterpart.
    uint64_t edgeId = 0;
    for (auto const& edge : automaton.getEdges()) {
        edges.emplace_back(edgeId, edge, abstractionInformation, smtSolverFactory, useDecomposition, addPredicatesForValidBlocks, debug);
        ++edgeId;
    }

    if (automaton.getNumberOfLocations() > 1) {
        locationVariables = abstractionInformation.addLocationVariables(automaton.getLocationExpressionVariable(), automaton.getNumberOfLocations() - 1).first;
    }
}

template<typename ValueType>
void AutomatonAbstractor<ValueType>::refine(std::vector<uint_fast64_t> const& predicates) {
    for (uint_fast64_t index = 0; index < edges.size(); ++index) {
        STORM_LOG_TRACE("Refining edge with index " << index << ".");
        edges[index].refine(predicates);
    }
}

template<typename ValueType>
storm::expressions::Expression const& AutomatonAbstractor<ValueType>::getGuard(uint64_t player1Choice) const {
    return edges[player1Choice].getGuard();
}

template<typename ValueType>
uint64_t AutomatonAbstractor<ValueType>::getNumberOfUpdates(uint64_t player1Choice) const {
    return edges[player1Choice].getNumberOfUpdates(player1Choice);
}

template<typename ValueType>
std::map<storm::expressions::Variable, storm::expressions::Expression> AutomatonAbstractor<ValueType>::getVariableUpdates(uint64_t player1Choice,
                                                                                                                          uint64_t auxiliaryChoice) const {
    return edges[player1Choice].getVariableUpdates(auxiliaryChoice);
}

template<typename ValueType>
std::set<storm::expressions::Variable> const& AutomatonAbstractor<ValueType>::getAssignedVariables(uint64_t player1Choice) const {
    return edges[player1Choice].getAssignedVariables();
}

template<typename ValueType>
GameBddResult AutomatonAbstractor<ValueType>::abstract() {
    // First, we retrieve the abstractions of all commands.
    std::vector<GameBddResult> edgeDdsAndUsedOptionVariableCounts;
    uint_fast64_t maximalNumberOfUsedOptionVariables = 0;
    for (auto& edge : edges) {
        edgeDdsAndUsedOptionVariableCounts.push_back(edge.abstract());
        maximalNumberOfUsedOptionVariables = std::max(maximalNumberOfUsedOptionVariables, edgeDdsAndUsedOptionVariableCounts.back().numberOfPlayer2Variables);
    }

    // Then, we build the module BDD by adding the single command DDs. We need to make sure that all command
    // DDs use the same amount DD variable encoding the choices of player 2.
    storm::dd::Bdd result = this->getAbstractionInformation().getDdManager().getBddZero();
    for (auto const& edgeDd : edgeDdsAndUsedOptionVariableCounts) {
        result |= edgeDd.bdd && this->getAbstractionInformation().encodePlayer2Choice(1, edgeDd.numberOfPlayer2Variables, maximalNumberOfUsedOptionVariables);
    }
    return GameBddResult(result, maximalNumberOfUsedOptionVariables);
}

template<typename ValueType>
BottomStateResult AutomatonAbstractor<ValueType>::getBottomStateTransitions(storm::dd::Bdd const& reachableStates, uint_fast64_t numberOfPlayer2Variables) {
    BottomStateResult result(this->getAbstractionInformation().getDdManager().getBddZero(), this->getAbstractionInformation().getDdManager().getBddZero());

    for (auto& edge : edges) {
        BottomStateResult commandBottomStateResult = edge.getBottomStateTransitions(reachableStates, numberOfPlayer2Variables, locationVariables);
        result.states |= commandBottomStateResult.states;
        result.transitions |= commandBottomStateResult.transitions;
    }

    return result;
}

template<typename ValueType>
storm::dd::Add<ValueType> AutomatonAbstractor<ValueType>::getEdgeDecoratorAdd() const {
    storm::dd::Add<ValueType> result = this->getAbstractionInformation().getDdManager().template getAddZero<ValueType>();
    for (auto const& edge : edges) {
        result += edge.getEdgeDecoratorAdd(locationVariables);
    }
    return result;
}

template<typename ValueType>
storm::dd::Bdd AutomatonAbstractor<ValueType>::getInitialLocationsBdd() const {
    if (automaton.get().getNumberOfLocations() == 1) {
        return this->getAbstractionInformation().getDdManager().getBddOne();
    }

    std::set<uint64_t> const& initialLocationIndices = automaton.get().getInitialLocationIndices();
    storm::dd::Bdd result = this->getAbstractionInformation().getDdManager().getBddZero();
    for (auto const& initialLocationIndex : initialLocationIndices) {
        result |= this->getAbstractionInformation().encodeLocation(locationVariables.get().first, initialLocationIndex);
    }
    return result;
}

template<typename ValueType>
std::vector<EdgeAbstractor<ValueType>> const& AutomatonAbstractor<ValueType>::getEdges() const {
    return edges;
}

template<typename ValueType>
std::vector<EdgeAbstractor<ValueType>>& AutomatonAbstractor<ValueType>::getEdges() {
    return edges;
}

template<typename ValueType>
std::size_t AutomatonAbstractor<ValueType>::getNumberOfEdges() const {
    return edges.size();
}

template<typename ValueType>
AbstractionInformation const& AutomatonAbstractor<ValueType>::getAbstractionInformation() const {
    return abstractionInformation.get();
}

template<typename ValueType>
void AutomatonAbstractor<ValueType>::notifyGuardsArePredicates() {
    for (auto& edge : edges) {
        edge.notifyGuardIsPredicate();
    }
}

template class AutomatonAbstractor<double>;
template class AutomatonAbstractor<storm::RationalNumber>;
}  // namespace jani
}  // namespace abstraction
}  // namespace storm::gbar
