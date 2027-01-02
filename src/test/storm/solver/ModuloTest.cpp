#include "storm-config.h"
#include "test/storm_gtest.h"

#include "storm/exceptions/NotImplementedException.h"
#include "storm/expressions/ExpressionManager.h"
#include "storm/solver/SmtSolver.h"
#include "test/SmtSolverTestUtils.h"

namespace {
class ModuloTest : public ::testing::TestWithParam<storm::solver::SmtSolverType> {};

TEST_P(ModuloTest, IntegerModulo) {
    using Result = storm::solver::SmtSolver::CheckResult;
    auto manager = std::make_shared<storm::expressions::ExpressionManager>();
    auto x = manager->declareIntegerVariable("x").getExpression();
    auto y = manager->declareIntegerVariable("y").getExpression();
    auto solver = storm::test::smtSolverFactory(GetParam())->create(*manager);

    for (int64_t a = -7; a <= 7; ++a) {
        for (int64_t b : {1, 2, 3}) {
            SCOPED_TRACE(::testing::Message() << a << " mod " << b);
            auto expected = manager->integer(((a % b) + b) % b);
            for (bool symbolic : {false, true}) {
                if (symbolic && GetParam() == storm::solver::SmtSolverType::Mathsat) {
                    continue;  // MathSAT requires a constant modulus.
                }
                auto modulo = x % (symbolic ? y : manager->integer(b));
                solver->push();
                solver->add(x == manager->integer(a));
                solver->add(y == manager->integer(b));
                solver->push();
                solver->add(modulo == expected);
                EXPECT_EQ(Result::Sat, solver->check());
                solver->pop();
                solver->add(modulo != expected);
                EXPECT_EQ(Result::Unsat, solver->check());
                solver->pop();
            }
        }
    }
}

TEST_P(ModuloTest, UnsupportedOperands) {
    auto manager = std::make_shared<storm::expressions::ExpressionManager>();
    auto r = manager->declareRationalVariable("r").getExpression();
    auto x = manager->declareIntegerVariable("x").getExpression();
    auto solver = storm::test::smtSolverFactory(GetParam())->create(*manager);
    STORM_SILENT_EXPECT_THROW(solver->add(r % manager->rational(2) == manager->rational(1)), storm::exceptions::NotImplementedException);
    if (GetParam() == storm::solver::SmtSolverType::Mathsat) {
        STORM_SILENT_EXPECT_THROW(solver->add(manager->integer(7) % x == manager->integer(1)), storm::exceptions::NotImplementedException);
    }
}

INSTANTIATE_TEST_SUITE_P(SmtSolvers, ModuloTest, ::testing::ValuesIn(storm::test::smtSolversUnderTest()), storm::test::smtSolverName);
GTEST_ALLOW_UNINSTANTIATED_PARAMETERIZED_TEST(ModuloTest);
}  // namespace
