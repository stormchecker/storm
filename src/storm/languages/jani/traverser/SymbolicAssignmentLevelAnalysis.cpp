#include "storm/languages/jani/traverser/SymbolicAssignmentLevelAnalysis.h"

#include <functional>
#include <vector>

#include "storm/exceptions/NotSupportedException.h"
#include "storm/languages/jani/Assignment.h"
#include "storm/languages/jani/Automaton.h"
#include "storm/languages/jani/Location.h"
#include "storm/languages/jani/Model.h"
#include "storm/languages/jani/Variable.h"
#include "storm/languages/jani/traverser/JaniTraverser.h"
#include "storm/languages/jani/types/AllJaniTypes.h"

namespace storm {
namespace jani {

int64_t SymbolicAssignmentLevels::lowestLevel() const {
    return levels.empty() ? 0 : *levels.begin();
}

bool SymbolicAssignmentLevels::isPassed(storm::expressions::Variable const& variable) const {
    return passedTransientVariables.contains(variable);
}

bool SymbolicAssignmentLevels::isReadAsSuccessor(storm::expressions::Variable const& variable, int64_t level) const {
    auto it = writeLevel.find(variable);
    return it != writeLevel.end() && it->second < level;
}

namespace {
struct CollectedAssignments {
    // The assignments on edges and their destinations.
    std::vector<std::reference_wrapper<Assignment const>> edgeAssignments;
    std::map<storm::expressions::Variable, std::reference_wrapper<Variable const>> transientVariables;
};

class AssignmentCollector : public ConstJaniTraverser {
   public:
    CollectedAssignments collect(Model const& model) {
        CollectedAssignments result;
        ConstJaniTraverser::traverse(model, &result);
        return result;
    }

    virtual void traverse(Variable const& variable, boost::any const& data) override {
        if (variable.isTransient()) {
            boost::any_cast<CollectedAssignments*>(data)->transientVariables.emplace(variable.getExpressionVariable(), variable);
        }
    }

    virtual void traverse(Location const&, boost::any const&) override {
        // The transient values of locations are not edge assignments.
    }

    virtual void traverse(Assignment const& assignment, boost::any const& data) override {
        boost::any_cast<CollectedAssignments*>(data)->edgeAssignments.emplace_back(assignment);
    }
};
}  // namespace

SymbolicAssignmentLevels analyzeSymbolicAssignmentLevels(Model const& model) {
    SymbolicAssignmentLevels info;
    CollectedAssignments collected = AssignmentCollector().collect(model);

    auto constantsSubstitution = model.getConstantsSubstitution();
    for (auto const& [expressionVariable, variable] : collected.transientVariables) {
        if (variable.get().hasInitExpression()) {
            info.transientInitialValues.emplace(expressionVariable, variable.get().getInitExpression().substitute(constantsSubstitution));
        }
    }

    if (model.usesAssignmentLevels() && model.getModelType() == ModelType::MA) {
        throw storm::exceptions::NotSupportedException() << "Markov automata with assignment levels are not supported.";
    }

    // Determine the unique write level of every variable.
    for (Assignment const& assignment : collected.edgeAssignments) {
        info.levels.insert(assignment.getLevel());
        auto it = info.writeLevel.emplace(assignment.getExpressionVariable(), assignment.getLevel()).first;
        if (it->second != assignment.getLevel()) {
            throw storm::exceptions::NotSupportedException()
                << "Variable '" << assignment.getExpressionVariable().getName() << "' is assigned at levels " << std::min(it->second, assignment.getLevel())
                << " and " << std::max(it->second, assignment.getLevel())
                << ", but the symbolic engine requires every variable to be assigned at a single level.";
        }
    }

    // Determine the passed transient variables.
    auto passedValuesReadBy = [&](Assignment const& assignment) {
        std::set<storm::expressions::Variable> result;
        for (auto const& variable : assignment.getAssignedExpression().getVariables()) {
            if (collected.transientVariables.contains(variable) && info.isReadAsSuccessor(variable, assignment.getLevel())) {
                result.insert(variable);
            }
        }
        return result;
    };
    for (Assignment const& assignment : collected.edgeAssignments) {
        auto passed = passedValuesReadBy(assignment);
        info.passedTransientVariables.insert(passed.begin(), passed.end());
    }

    for (auto const& expressionVariable : info.passedTransientVariables) {
        Variable const& variable = collected.transientVariables.at(expressionVariable);
        auto const& type = variable.getType();
        bool supportedType = (type.isBasicType() && type.asBasicType().isBooleanType()) || (type.isBoundedType() && type.asBoundedType().isIntegerType());
        if (!supportedType) {
            throw storm::exceptions::NotSupportedException()
                << "Transient variable '" << variable.getName()
                << "' is read at a level above the one where it is written, which the symbolic engine only supports for Boolean and bounded integer variables.";
        }
        if (!variable.hasInitExpression()) {
            throw storm::exceptions::NotSupportedException() << "Transient variable '" << variable.getName() << "' has no initial value.";
        }
    }

    // Transient variables that are not passed on (for example reward variables) may not depend on passed values.
    for (Assignment const& assignment : collected.edgeAssignments) {
        if (!assignment.isTransient() || info.isPassed(assignment.getExpressionVariable())) {
            continue;
        }
        auto passed = passedValuesReadBy(assignment);
        if (!passed.empty()) {
            throw storm::exceptions::NotSupportedException()
                << "Transient variable '" << assignment.getExpressionVariable().getName() << "' is assigned a value that depends on '"
                << passed.begin()->getName()
                << "', which is written at a lower level within the same step. The symbolic engine does not support this for transient variables that are not "
                   "read at a higher level (such as reward variables).";
        }
    }

    // The transient values of locations are evaluated in a state, not in a step, so they may not read passed values.
    for (auto const& automaton : model.getAutomata()) {
        for (auto const& location : automaton.getLocations()) {
            for (auto const& assignment : location.getAssignments()) {
                for (auto const& variable : assignment.getAssignedExpression().getVariables()) {
                    if (info.isPassed(variable)) {
                        throw storm::exceptions::NotSupportedException()
                            << "Transient variable '" << assignment.getExpressionVariable().getName() << "' is assigned a value in location '"
                            << location.getName() << "' of automaton '" << automaton.getName() << "' that depends on '" << variable.getName()
                            << "', which is read at a level above the one where it is written. The symbolic engine does not support this.";
                    }
                }
            }
        }
    }
    return info;
}

}  // namespace jani
}  // namespace storm
