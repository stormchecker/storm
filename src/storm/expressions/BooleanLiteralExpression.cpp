#include "storm/expressions/BooleanLiteralExpression.h"
#include "storm/expressions/ExpressionManager.h"
#include "storm/expressions/ExpressionVisitor.h"

namespace storm {
namespace expressions {
BooleanLiteralExpression::BooleanLiteralExpression(ExpressionManager const& manager, bool value)
    : BaseExpression(manager, manager.getBooleanType()), value(value) {
    // Intentionally left empty.
}

bool BooleanLiteralExpression::evaluateAsBool(Valuation const*) const {
    return this->getValue();
}

bool BooleanLiteralExpression::isLiteral() const {
    return true;
}

bool BooleanLiteralExpression::isTrue() const {
    return this->getValue() == true;
}

bool BooleanLiteralExpression::isFalse() const {
    return this->getValue() == false;
}

void BooleanLiteralExpression::gatherVariablesImpl(std::set<storm::expressions::Variable>&, VariableGatheringCache&) const {}

std::shared_ptr<BaseExpression const> BooleanLiteralExpression::simplifyImpl(SimplificationCache&) const {
    return this->shared_from_this();
}

boost::any BooleanLiteralExpression::accept(ExpressionVisitor& visitor, boost::any const& data) const {
    return visitor.visit(*this, data);
}

bool BooleanLiteralExpression::isBooleanLiteralExpression() const {
    return true;
}

bool BooleanLiteralExpression::getValue() const {
    return this->value;
}

void BooleanLiteralExpression::printToStream(std::ostream& stream) const {
    stream << (this->getValue() ? "true" : "false");
}
}  // namespace expressions
}  // namespace storm
