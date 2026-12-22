#pragma once

#include <unordered_set>

#include "storm/exceptions/InvalidArgumentException.h"
#include "storm/expressions/BaseExpression.h"
#include "storm/expressions/Expression.h"
#include "storm/expressions/OperatorType.h"
#include "storm/solver/SmtSolver.h"
#include "storm/utility/macros.h"

namespace storm::generator {

// The solver contains only the variable ranges at this point. Check divisors
// before adding the initial predicate, which could mask invalid valuations.
inline void addInitialStateExpression(storm::solver::SmtSolver& solver, storm::expressions::Expression const& initial) {
    std::unordered_set<storm::expressions::BaseExpression const*> visited;
    auto checkDivisors = [&](auto const& self, storm::expressions::BaseExpression const& node) -> void {
        if (!visited.insert(&node).second) {
            return;
        }
        for (uint_fast64_t i = 0; i < node.getArity(); ++i) {
            self(self, *node.getOperand(i));
        }
        if (node.isBinaryNumericalFunctionExpression() && node.getOperator() == storm::expressions::OperatorType::Modulo) {
            auto divisor = node.getOperand(1)->toExpression();
            if (!divisor.containsVariables()) {
                STORM_LOG_THROW(divisor.evaluateAsInt() > 0, storm::exceptions::InvalidArgumentException,
                                "Modulo requires a positive divisor, got " << divisor << ".");
                return;
            }
            solver.push();
            solver.add(divisor <= 0);
            auto result = solver.check();
            solver.pop();
            STORM_LOG_THROW(result == storm::solver::SmtSolver::CheckResult::Unsat, storm::exceptions::InvalidArgumentException,
                            "Cannot establish that modulo divisor " << divisor << " is positive over the declared variable ranges.");
        }
    };
    checkDivisors(checkDivisors, initial.getBaseExpression());
    solver.add(initial);
}

}  // namespace storm::generator
