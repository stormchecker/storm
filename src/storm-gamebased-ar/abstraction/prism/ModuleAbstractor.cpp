#include "storm-gamebased-ar/abstraction/prism/ModuleAbstractor.h"

#include "storm-gamebased-ar/abstraction/AbstractionInformation.h"
#include "storm-gamebased-ar/abstraction/BottomStateResult.h"
#include "storm-gamebased-ar/abstraction/GameBddResult.h"
#include "storm/adapters/RationalNumberAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/DdManager.h"
#include "storm/languages/prism/Module.h"
#include "storm/utility/macros.h"

namespace storm::gbar {
namespace abstraction {
namespace prism {

template<typename ValueType>
ModuleAbstractor<ValueType>::ModuleAbstractor(storm::prism::Module const& module, AbstractionInformation& abstractionInformation,
                                              std::shared_ptr<storm::utility::solver::SmtSolverFactory> const& smtSolverFactory, bool useDecomposition,
                                              bool addPredicatesForValidBlocks, bool debug)
    : smtSolverFactory(smtSolverFactory), abstractionInformation(abstractionInformation), commands(), module(module) {
    // For each concrete command, we create an abstract counterpart.
    for (auto const& command : module.getCommands()) {
        commands.emplace_back(command, abstractionInformation, smtSolverFactory, useDecomposition, addPredicatesForValidBlocks, debug);
    }
}

template<typename ValueType>
void ModuleAbstractor<ValueType>::refine(std::vector<uint_fast64_t> const& predicates) {
    for (uint_fast64_t index = 0; index < commands.size(); ++index) {
        STORM_LOG_TRACE("Refining command with index " << index << ".");
        commands[index].refine(predicates);
    }
}

template<typename ValueType>
storm::expressions::Expression const& ModuleAbstractor<ValueType>::getGuard(uint64_t player1Choice) const {
    return commands[player1Choice].getGuard();
}

template<typename ValueType>
uint64_t ModuleAbstractor<ValueType>::getNumberOfUpdates(uint64_t player1Choice) const {
    return commands[player1Choice].getNumberOfUpdates(player1Choice);
}

template<typename ValueType>
std::map<storm::expressions::Variable, storm::expressions::Expression> ModuleAbstractor<ValueType>::getVariableUpdates(uint64_t player1Choice,
                                                                                                                       uint64_t auxiliaryChoice) const {
    return commands[player1Choice].getVariableUpdates(auxiliaryChoice);
}

template<typename ValueType>
std::set<storm::expressions::Variable> const& ModuleAbstractor<ValueType>::getAssignedVariables(uint64_t player1Choice) const {
    return commands[player1Choice].getAssignedVariables();
}

template<typename ValueType>
GameBddResult ModuleAbstractor<ValueType>::abstract() {
    // First, we retrieve the abstractions of all commands.
    std::vector<GameBddResult> commandDdsAndUsedOptionVariableCounts;
    uint_fast64_t maximalNumberOfUsedOptionVariables = 0;
    for (auto& command : commands) {
        commandDdsAndUsedOptionVariableCounts.push_back(command.abstract());
        maximalNumberOfUsedOptionVariables =
            std::max(maximalNumberOfUsedOptionVariables, commandDdsAndUsedOptionVariableCounts.back().numberOfPlayer2Variables);
    }

    // Then, we build the module BDD by adding the single command DDs. We need to make sure that all command
    // DDs use the same amount DD variable encoding the choices of player 2.
    storm::dd::Bdd result = this->getAbstractionInformation().getDdManager().getBddZero();
    for (auto const& commandDd : commandDdsAndUsedOptionVariableCounts) {
        result |=
            commandDd.bdd && this->getAbstractionInformation().encodePlayer2Choice(1, commandDd.numberOfPlayer2Variables, maximalNumberOfUsedOptionVariables);
    }
    return GameBddResult(result, maximalNumberOfUsedOptionVariables);
}

template<typename ValueType>
BottomStateResult ModuleAbstractor<ValueType>::getBottomStateTransitions(storm::dd::Bdd const& reachableStates, uint_fast64_t numberOfPlayer2Variables) {
    BottomStateResult result(this->getAbstractionInformation().getDdManager().getBddZero(), this->getAbstractionInformation().getDdManager().getBddZero());

    for (auto& command : commands) {
        BottomStateResult commandBottomStateResult = command.getBottomStateTransitions(reachableStates, numberOfPlayer2Variables);
        result.states |= commandBottomStateResult.states;
        result.transitions |= commandBottomStateResult.transitions;
    }

    return result;
}

template<typename ValueType>
storm::dd::Add<ValueType> ModuleAbstractor<ValueType>::getCommandUpdateProbabilitiesAdd() const {
    storm::dd::Add<ValueType> result = this->getAbstractionInformation().getDdManager().template getAddZero<ValueType>();
    for (auto const& command : commands) {
        result += command.getCommandUpdateProbabilitiesAdd();
    }
    return result;
}

template<typename ValueType>
std::vector<CommandAbstractor<ValueType>> const& ModuleAbstractor<ValueType>::getCommands() const {
    return commands;
}

template<typename ValueType>
std::vector<CommandAbstractor<ValueType>>& ModuleAbstractor<ValueType>::getCommands() {
    return commands;
}

template<typename ValueType>
AbstractionInformation const& ModuleAbstractor<ValueType>::getAbstractionInformation() const {
    return abstractionInformation.get();
}

template<typename ValueType>
void ModuleAbstractor<ValueType>::notifyGuardsArePredicates() {
    for (auto& command : commands) {
        command.notifyGuardIsPredicate();
    }
}

template class ModuleAbstractor<double>;
template class ModuleAbstractor<storm::RationalNumber>;
}  // namespace prism
}  // namespace abstraction
}  // namespace storm::gbar
