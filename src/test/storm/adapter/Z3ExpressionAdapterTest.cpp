#include "storm-config.h"
#include "test/storm_gtest.h"

#include <memory>

#ifdef STORM_HAVE_Z3
#include "storm/adapters/Z3ExpressionAdapter.h"
#include "storm/exceptions/NotImplementedException.h"
#include "storm/expressions/BinaryNumericalFunctionExpression.h"
#include "storm/expressions/ExpressionManager.h"
#include "storm/expressions/OperatorType.h"
#include "storm/expressions/SimpleValuation.h"
#include "storm/settings/SettingsManager.h"

TEST(Z3ExpressionAdapter, StormToZ3Basic) {
    z3::context ctx;
    z3::solver s(ctx);
    z3::expr conjecture = ctx.bool_val(false);

    std::shared_ptr<storm::expressions::ExpressionManager> manager(new storm::expressions::ExpressionManager());
    storm::adapters::Z3ExpressionAdapter adapter(*manager, ctx);

    storm::expressions::Expression exprTrue = manager->boolean(true);
    z3::expr z3True = ctx.bool_val(true);
    ASSERT_NO_THROW(conjecture = !z3::expr(ctx, Z3_mk_iff(ctx, adapter.translateExpression(exprTrue), z3True)));
    s.add(conjecture);
    ASSERT_TRUE(s.check() == z3::unsat);
    s.reset();

    storm::expressions::Expression exprFalse = manager->boolean(false);
    z3::expr z3False = ctx.bool_val(false);
    ASSERT_NO_THROW(conjecture = !z3::expr(ctx, Z3_mk_iff(ctx, adapter.translateExpression(exprFalse), z3False)));
    s.add(conjecture);
    ASSERT_TRUE(s.check() == z3::unsat);
    s.reset();

    storm::expressions::Variable x = manager->declareBooleanVariable("x");
    storm::expressions::Variable y = manager->declareBooleanVariable("y");
    storm::expressions::Expression exprConjunction = x && y;
    z3::expr z3Conjunction = (ctx.bool_const("x") && ctx.bool_const("y"));

    ASSERT_NO_THROW(conjecture = !z3::expr(ctx, Z3_mk_iff(ctx, adapter.translateExpression(exprConjunction), z3Conjunction)));
    s.add(conjecture);
    ASSERT_TRUE(s.check() == z3::unsat);
    s.reset();

    storm::expressions::Expression exprNor = !(x || y);
    z3::expr z3Nor = !(ctx.bool_const("x") || ctx.bool_const("y"));
    ASSERT_NO_THROW(adapter.translateExpression(exprNor));  // Variables already created in adapter.
    ASSERT_NO_THROW(conjecture = !z3::expr(ctx, Z3_mk_iff(ctx, adapter.translateExpression(exprNor), z3Nor)));
    s.add(conjecture);
    ASSERT_TRUE(s.check() == z3::unsat);
    s.reset();
}

TEST(Z3ExpressionAdapter, StormToZ3Integer) {
    z3::context ctx;
    z3::solver s(ctx);
    z3::expr conjecture = ctx.bool_val(false);

    std::shared_ptr<storm::expressions::ExpressionManager> manager(new storm::expressions::ExpressionManager());
    storm::adapters::Z3ExpressionAdapter adapter(*manager, ctx);

    storm::expressions::Variable x = manager->declareIntegerVariable("x");
    storm::expressions::Variable y = manager->declareIntegerVariable("y");

    storm::expressions::Expression exprAdd = x + y < -y;
    z3::expr z3Add = (ctx.int_const("x") + ctx.int_const("y") < -ctx.int_const("y"));
    ASSERT_NO_THROW(conjecture = !z3::expr(ctx, Z3_mk_iff(ctx, adapter.translateExpression(exprAdd), z3Add)));
    s.add(conjecture);
    ASSERT_TRUE(s.check() == z3::unsat);
    s.reset();

    storm::expressions::Expression exprMult = !(x * y == y);
    z3::expr z3Mult = !(ctx.int_const("x") * ctx.int_const("y") == ctx.int_const("y"));
    ASSERT_NO_THROW(conjecture = !z3::expr(ctx, Z3_mk_iff(ctx, adapter.translateExpression(exprMult), z3Mult)));
    s.add(conjecture);
    ASSERT_TRUE(s.check() == z3::unsat);
    s.reset();
}

TEST(Z3ExpressionAdapter, StormToZ3Real) {
    z3::context ctx;
    z3::solver s(ctx);
    z3::expr conjecture = ctx.bool_val(false);

    std::shared_ptr<storm::expressions::ExpressionManager> manager(new storm::expressions::ExpressionManager());
    storm::adapters::Z3ExpressionAdapter adapter(*manager, ctx);

    storm::expressions::Variable x = manager->declareRationalVariable("x");
    storm::expressions::Variable y = manager->declareRationalVariable("y");

    storm::expressions::Expression exprAdd = x + y < -y;
    z3::expr z3Add = (ctx.real_const("x") + ctx.real_const("y") < -ctx.real_const("y"));
    ASSERT_NO_THROW(conjecture = !z3::expr(ctx, Z3_mk_iff(ctx, adapter.translateExpression(exprAdd), z3Add)));
    s.add(conjecture);
    ASSERT_TRUE(s.check() == z3::unsat);
    s.reset();

    storm::expressions::Expression exprMult = !(x * y == y);
    z3::expr z3Mult = !(ctx.real_const("x") * ctx.real_const("y") == ctx.real_const("y"));
    ASSERT_NO_THROW(conjecture = !z3::expr(ctx, Z3_mk_iff(ctx, adapter.translateExpression(exprMult), z3Mult)));
    s.add(conjecture);
    ASSERT_TRUE(s.check() == z3::unsat);
    s.reset();
}

TEST(Z3ExpressionAdapter, StormToZ3FloorCeil) {
    z3::context ctx;
    z3::solver s(ctx);
    z3::expr conjecture = ctx.bool_val(false);

    std::shared_ptr<storm::expressions::ExpressionManager> manager(new storm::expressions::ExpressionManager());
    storm::adapters::Z3ExpressionAdapter adapter(*manager, ctx);

    storm::expressions::Variable d = manager->declareRationalVariable("d");
    storm::expressions::Variable i = manager->declareIntegerVariable("i");

    storm::expressions::Expression exprFloor = storm::expressions::floor(d) == i && d > manager->rational(4.1) && d < manager->rational(4.991);
    z3::expr z3Floor = ctx.int_val(4) == ctx.int_const("i");

    conjecture = !z3::expr(ctx, Z3_mk_iff(ctx, adapter.translateExpression(exprFloor), z3Floor));
    ASSERT_NO_THROW(conjecture = !z3::expr(ctx, Z3_mk_iff(ctx, adapter.translateExpression(exprFloor), z3Floor)));
    s.add(conjecture);

    // It is not logically equivalent, so this should be satisfiable.
    ASSERT_TRUE(s.check() == z3::sat);
    s.reset();
    ASSERT_NO_THROW(conjecture = !z3::expr(ctx, Z3_mk_implies(ctx, adapter.translateExpression(exprFloor), z3Floor)));
    s.add(conjecture);

    // However, the left part implies the right one, which is why this should be unsatisfiable.
    ASSERT_TRUE(s.check() == z3::unsat);
    s.reset();

    storm::expressions::Expression exprCeil = storm::expressions::ceil(d) == i && d > manager->rational(4.1) && d < manager->rational(4.991);
    z3::expr z3Ceil = ctx.int_val(5) == ctx.int_const("i");

    ASSERT_NO_THROW(conjecture = !z3::expr(ctx, Z3_mk_iff(ctx, adapter.translateExpression(exprCeil), z3Ceil)));
    s.add(conjecture);
    // It is not logically equivalent, so this should be satisfiable.
    ASSERT_TRUE(s.check() == z3::sat);
    s.reset();
    ASSERT_NO_THROW(conjecture = !z3::expr(ctx, Z3_mk_implies(ctx, adapter.translateExpression(exprCeil), z3Ceil)));
    s.add(conjecture);

    // However, the left part implies the right one, which is why this should be unsatisfiable.
    ASSERT_TRUE(s.check() == z3::unsat);
    s.reset();
}

TEST(Z3ExpressionAdapter, StormToZ3Modulo) {
    z3::context ctx;
    z3::solver s(ctx);

    std::shared_ptr<storm::expressions::ExpressionManager> manager(new storm::expressions::ExpressionManager());
    storm::adapters::Z3ExpressionAdapter adapter(*manager, ctx);

    storm::expressions::Variable x = manager->declareIntegerVariable("x");
    storm::expressions::Variable y = manager->declareIntegerVariable("y");

    // The modulo operator itself and the expression that the PRISM and JANI parsers create for mod and %.
    storm::expressions::Expression remainder(std::make_shared<storm::expressions::BinaryNumericalFunctionExpression>(
        *manager, manager->getIntegerType(), x.getExpression().getBaseExpressionPointer(), y.getExpression().getBaseExpressionPointer(),
        storm::expressions::BinaryNumericalFunctionExpression::OperatorType::Modulo));
    storm::expressions::Expression modulo = x.getExpression() % y.getExpression();

    storm::expressions::SimpleValuation valuation(manager);
    for (int64_t a = -7; a <= 7; ++a) {
        for (int64_t b : {-3, -2, -1, 1, 2, 3}) {
            valuation.setIntegerValue(x, a);
            valuation.setIntegerValue(y, b);
            // Storm evaluates the operator like C++'s %, whose result has the sign of the left operand (unlike Z3's mod).
            EXPECT_EQ(a % b, remainder.evaluateAsInt(&valuation));
            for (auto const& expression : {remainder, modulo}) {
                int64_t expected = expression.evaluateAsInt(&valuation);
                storm::expressions::Expression assignment = x == manager->integer(a) && y == manager->integer(b);
                s.add(adapter.translateExpression(assignment && expression == manager->integer(expected)));
                EXPECT_EQ(z3::sat, s.check()) << expression << " with x = " << a << ", y = " << b;
                s.reset();
                s.add(adapter.translateExpression(assignment && expression != manager->integer(expected)));
                EXPECT_EQ(z3::unsat, s.check()) << expression << " with x = " << a << ", y = " << b;
                s.reset();
            }
        }
    }

    storm::expressions::Variable r = manager->declareRationalVariable("r");
    EXPECT_THROW(adapter.translateExpression(r.getExpression() % manager->rational(2) == manager->rational(1)), storm::exceptions::NotImplementedException);
}

TEST(Z3ExpressionAdapter, Z3ToStormBasic) {
    z3::context ctx;

    std::shared_ptr<storm::expressions::ExpressionManager> manager(new storm::expressions::ExpressionManager());
    manager->declareBooleanVariable("x");
    manager->declareBooleanVariable("y");
    storm::adapters::Z3ExpressionAdapter adapter(*manager, ctx);

    z3::expr z3True = ctx.bool_val(true);
    storm::expressions::Expression exprTrue;
    exprTrue = adapter.translateExpression(z3True);
    ASSERT_TRUE(exprTrue.isTrue());

    z3::expr z3False = ctx.bool_val(false);
    storm::expressions::Expression exprFalse;
    exprFalse = adapter.translateExpression(z3False);
    ASSERT_TRUE(exprFalse.isFalse());

    z3::expr z3Conjunction = (ctx.bool_const("x") && ctx.bool_const("y"));
    storm::expressions::Expression exprConjunction;
    (exprConjunction = adapter.translateExpression(z3Conjunction));
    ASSERT_EQ(storm::expressions::OperatorType::And, exprConjunction.getOperator());
    ASSERT_TRUE(exprConjunction.getOperand(0).isVariable());
    ASSERT_EQ("x", exprConjunction.getOperand(0).getIdentifier());
    ASSERT_TRUE(exprConjunction.getOperand(1).isVariable());
    ASSERT_EQ("y", exprConjunction.getOperand(1).getIdentifier());

    z3::expr z3Nor = !(ctx.bool_const("x") || ctx.bool_const("y"));
    storm::expressions::Expression exprNor;
    (exprNor = adapter.translateExpression(z3Nor));
    ASSERT_EQ(storm::expressions::OperatorType::Not, exprNor.getOperator());
    ASSERT_EQ(storm::expressions::OperatorType::Or, exprNor.getOperand(0).getOperator());
    ASSERT_TRUE(exprNor.getOperand(0).getOperand(0).isVariable());
    ASSERT_EQ("x", exprNor.getOperand(0).getOperand(0).getIdentifier());
    ASSERT_TRUE(exprNor.getOperand(0).getOperand(1).isVariable());
    ASSERT_EQ("y", exprNor.getOperand(0).getOperand(1).getIdentifier());
}

TEST(Z3ExpressionAdapter, Z3ToStormNaryArithmetic) {
    z3::context ctx;

    std::shared_ptr<storm::expressions::ExpressionManager> manager(new storm::expressions::ExpressionManager());
    storm::expressions::Variable x = manager->declareIntegerVariable("x");
    storm::expressions::Variable y = manager->declareIntegerVariable("y");
    storm::expressions::Variable z = manager->declareIntegerVariable("z");
    storm::adapters::Z3ExpressionAdapter adapter(*manager, ctx);

    storm::expressions::SimpleValuation valuation(manager);
    valuation.setIntegerValue(x, 2);
    valuation.setIntegerValue(y, 3);
    valuation.setIntegerValue(z, 5);

    // Keep the z3::expr objects alive while the raw ASTs are used.
    z3::expr const xExpr = ctx.int_const("x");
    z3::expr const yExpr = ctx.int_const("y");
    z3::expr const zExpr = ctx.int_const("z");
    Z3_ast args[] = {xExpr, yExpr, zExpr};
    z3::expr z3Sum(ctx, Z3_mk_add(ctx, 3, args));
    z3::expr z3Product(ctx, Z3_mk_mul(ctx, 3, args));
    ASSERT_EQ(3u, z3Sum.num_args());
    ASSERT_EQ(3u, z3Product.num_args());

    storm::expressions::Expression sum = adapter.translateExpression(z3Sum);
    storm::expressions::Expression product = adapter.translateExpression(z3Product);
    EXPECT_EQ(10, sum.evaluateAsInt(&valuation));
    EXPECT_EQ(30, product.evaluateAsInt(&valuation));
}

TEST(Z3ExpressionAdapter, Z3ToStormIntegerDivision) {
    z3::context ctx;

    std::shared_ptr<storm::expressions::ExpressionManager> manager(new storm::expressions::ExpressionManager());
    manager->declareIntegerVariable("x");
    manager->declareIntegerVariable("y");
    storm::adapters::Z3ExpressionAdapter adapter(*manager, ctx);

    z3::expr idiv = ctx.int_const("x") / ctx.int_const("y");
    ASSERT_EQ(Z3_OP_IDIV, idiv.decl().decl_kind());
    EXPECT_THROW(adapter.translateExpression(idiv), storm::exceptions::NotImplementedException);
}
#endif
