#include "storm-config.h"
#include "test/storm_gtest.h"

#include "storm-parsers/parser/ExpressionCreator.h"
#include "storm/adapters/RationalNumberAdapter.h"
#include "storm/exceptions/InvalidArgumentException.h"
#include "storm/expressions/Expression.h"
#include "storm/expressions/ExpressionEvaluator.h"
#include "storm/expressions/ExpressionManager.h"
#include "storm/expressions/ExprtkExpressionEvaluator.h"
#include "storm/expressions/OperatorType.h"
#include "storm/expressions/SimpleValuation.h"

TEST(ExpressionEvaluation, NaiveEvaluation) {
    std::shared_ptr<storm::expressions::ExpressionManager> manager(new storm::expressions::ExpressionManager());

    storm::expressions::Variable x;
    storm::expressions::Variable y;
    storm::expressions::Variable z;
    ASSERT_NO_THROW(x = manager->declareBooleanVariable("x"));
    ASSERT_NO_THROW(y = manager->declareIntegerVariable("y"));
    ASSERT_NO_THROW(z = manager->declareRationalVariable("z"));

    storm::expressions::SimpleValuation eval(manager);

    storm::expressions::Expression iteExpression = storm::expressions::ite(x, y + z, manager->integer(3) * z);

    eval.setRationalValue(z, 5.5);
    eval.setBooleanValue(x, true);
    for (int_fast64_t i = 0; i < 1000; ++i) {
        eval.setIntegerValue(y, 3 + i);
        EXPECT_NEAR(8.5 + i, iteExpression.evaluateAsDouble(&eval), 1e-6);
    }

    eval.setBooleanValue(x, false);
    for (int_fast64_t i = 0; i < 1000; ++i) {
        double zValue = i / static_cast<double>(10);
        eval.setRationalValue(z, zValue);
        EXPECT_NEAR(3 * zValue, iteExpression.evaluateAsDouble(&eval), 1e-6);
    }
}

TEST(ExpressionEvaluation, ExprTkEvaluation) {
    std::shared_ptr<storm::expressions::ExpressionManager> manager(new storm::expressions::ExpressionManager());

    storm::expressions::Variable x;
    storm::expressions::Variable y;
    storm::expressions::Variable z;
    ASSERT_NO_THROW(x = manager->declareBooleanVariable("x"));
    ASSERT_NO_THROW(y = manager->declareIntegerVariable("y"));
    ASSERT_NO_THROW(z = manager->declareRationalVariable("z"));

    storm::expressions::Expression iteExpression = storm::expressions::ite(x, y + z, manager->integer(3) * z);
    storm::expressions::ExprtkExpressionEvaluator eval(*manager);

    eval.setRationalValue(z, 5.5);
    eval.setBooleanValue(x, true);
    for (int_fast64_t i = 0; i < 1000; ++i) {
        eval.setIntegerValue(y, 3 + i);
        EXPECT_NEAR(8.5 + i, eval.asRational(iteExpression), 1e-6);
    }

    eval.setBooleanValue(x, false);
    for (int_fast64_t i = 0; i < 1000; ++i) {
        double zValue = i / static_cast<double>(10);
        eval.setRationalValue(z, zValue);
        EXPECT_NEAR(3 * zValue, eval.asRational(iteExpression), 1e-6);
    }
}

TEST(ExpressionEvaluation, NegativeModulo) {
    std::shared_ptr<storm::expressions::ExpressionManager> manager(new storm::expressions::ExpressionManager());

    storm::parser::ExpressionCreator creator(*manager);
    std::unordered_map<std::string, storm::expressions::Expression> mapping;
    creator.setIdentifierMapping(mapping);

    storm::expressions::Expression n = manager->integer(-1);
    storm::expressions::Expression mod = manager->integer(4);

    bool pass = true;
    storm::expressions::Expression expr = creator.createPowerModuloLogarithmExpression(n, storm::expressions::OperatorType::Modulo, mod, pass);

    storm::expressions::ExprtkExpressionEvaluator evaluator(*manager);
    EXPECT_EQ(3, evaluator.asInt(expr));
    EXPECT_EQ(3, expr.evaluateAsInt());
    EXPECT_EQ(storm::RationalNumber(3), expr.evaluateAsRational());
    EXPECT_DOUBLE_EQ(3, evaluator.asRational(expr));
    EXPECT_DOUBLE_EQ(3, expr.evaluateAsDouble());

    auto multiple = manager->integer(-4) % mod;
    EXPECT_EQ(0, multiple.evaluateAsInt());
    EXPECT_EQ(storm::RationalNumber(0), multiple.evaluateAsRational());
    EXPECT_DOUBLE_EQ(0, multiple.evaluateAsDouble());
    EXPECT_EQ(0, multiple.simplify().evaluateAsInt());
    EXPECT_EQ(0, evaluator.asInt(multiple));
}

TEST(ExpressionEvaluation, RationalFunctionModulo) {
    auto manager = std::make_shared<storm::expressions::ExpressionManager>();
    auto x = manager->declareIntegerVariable("moduloOperand");
    storm::expressions::ExpressionEvaluator<storm::RationalFunction> evaluator(*manager);
    auto four = manager->integer(4);
    auto half = manager->integer(1) / manager->integer(2);
    STORM_SILENT_EXPECT_THROW(evaluator.asRational(half % four), storm::exceptions::InvalidArgumentException);
    auto dividend = x.getExpression() % four;
    auto divisor = four % x.getExpression();
    STORM_SILENT_EXPECT_THROW(evaluator.asRational(dividend), storm::exceptions::InvalidArgumentException);
    STORM_SILENT_EXPECT_THROW(evaluator.asRational(divisor), storm::exceptions::InvalidArgumentException);

    for (int64_t value : {-3, 0}) {
        evaluator.setIntegerValue(x, value);
        STORM_SILENT_EXPECT_THROW(evaluator.asRational(divisor), storm::exceptions::InvalidArgumentException);
    }
    evaluator.setIntegerValue(x, -7);
    EXPECT_EQ(evaluator.asRational(manager->integer(1)), evaluator.asRational(dividend));
    EXPECT_EQ(evaluator.asRational(manager->integer(0)), evaluator.asRational(manager->integer(-4) % four));
    evaluator.setIntegerValue(x, 3);
    EXPECT_EQ(evaluator.asRational(manager->integer(1)), evaluator.asRational(divisor));
}

TEST(ExpressionEvaluation, NonpositiveModuloDivisor) {
    auto manager = std::make_shared<storm::expressions::ExpressionManager>();
    auto y = manager->declareIntegerVariable("y");
    auto x = manager->integer(-7);
    auto expression = x % y.getExpression();
    storm::expressions::SimpleValuation valuation(manager);
    storm::expressions::ExprtkExpressionEvaluator evaluator(*manager);
    for (int64_t b : {-3, 0}) {
        STORM_SILENT_EXPECT_THROW(x % manager->integer(b), storm::exceptions::InvalidArgumentException);
        valuation.setIntegerValue(y, b);
        evaluator.setIntegerValue(y, b);
        STORM_SILENT_EXPECT_THROW(expression.evaluateAsInt(&valuation), storm::exceptions::InvalidArgumentException);
        STORM_SILENT_EXPECT_THROW(expression.evaluateAsDouble(&valuation), storm::exceptions::InvalidArgumentException);
        STORM_SILENT_EXPECT_THROW(evaluator.asInt(expression), storm::exceptions::InvalidArgumentException);
    }
}
