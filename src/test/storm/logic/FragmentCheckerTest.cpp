#include "storm-config.h"
#include "test/storm_gtest.h"

#include "storm-parsers/parser/FormulaParser.h"
#include "storm/exceptions/WrongFormatException.h"
#include "storm/expressions/ExpressionManager.h"
#include "storm/logic/FragmentChecker.h"

TEST(FragmentCheckerTest, Propositional) {
    auto expManager = std::make_shared<storm::expressions::ExpressionManager>();
    storm::logic::FragmentChecker checker;
    storm::logic::FragmentSpecification prop = storm::logic::propositional();

    storm::parser::FormulaParser formulaParser(expManager);
    std::shared_ptr<storm::logic::Formula const> formula;

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("\"label\""));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, prop));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("true"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, prop));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("true | \"label\""));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, prop));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("!true"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, prop));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("true"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, prop));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F true]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, prop));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("false | P>0.5 [G \"label\"]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, prop));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F \"label\"]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, prop));
}

TEST(FragmentCheckerTest, Pctl) {
    auto expManager = std::make_shared<storm::expressions::ExpressionManager>();
    storm::logic::FragmentChecker checker;
    storm::logic::FragmentSpecification pctl = storm::logic::pctl();

    storm::parser::FormulaParser formulaParser(expManager);
    std::shared_ptr<storm::logic::Formula const> formula;

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("\"label\""));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F P=? [F \"label\"]]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("R=? [F \"label\"]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, pctl));
}

TEST(FragmentCheckerTest, Prctl) {
    auto expManager = std::make_shared<storm::expressions::ExpressionManager>();
    storm::logic::FragmentChecker checker;
    storm::logic::FragmentSpecification prctl = storm::logic::prctl();

    storm::parser::FormulaParser formulaParser(expManager);
    std::shared_ptr<storm::logic::Formula const> formula;

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("\"label\""));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, prctl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, prctl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F P=? [F \"label\"]]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, prctl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("R=? [F \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, prctl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("R=? [C<=3]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, prctl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F[0,1] \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, prctl));
}

TEST(FragmentCheckerTest, Csl) {
    auto expManager = std::make_shared<storm::expressions::ExpressionManager>();
    storm::logic::FragmentChecker checker;
    storm::logic::FragmentSpecification csl = storm::logic::csl();

    storm::parser::FormulaParser formulaParser(expManager);
    std::shared_ptr<storm::logic::Formula const> formula;

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("\"label\""));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, csl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, csl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F P=? [F \"label\"]]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, csl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("R=? [F \"label\"]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, csl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F[0,1] \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, csl));
}

TEST(FragmentCheckerTest, Csrl) {
    auto expManager = std::make_shared<storm::expressions::ExpressionManager>();
    storm::logic::FragmentChecker checker;
    storm::logic::FragmentSpecification csrl = storm::logic::csrl();

    storm::parser::FormulaParser formulaParser(expManager);
    std::shared_ptr<storm::logic::Formula const> formula;

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("\"label\""));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, csrl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, csrl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F P=? [F \"label\"]]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, csrl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("R=? [F \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, csrl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("R=? [C<=3]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, csrl));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F[0,1] \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, csrl));
}

TEST(FragmentCheckerTest, RecursionIntoSubformulas) {
    auto expManager = std::make_shared<storm::expressions::ExpressionManager>();
    storm::logic::FragmentChecker checker;
    storm::logic::FragmentSpecification pctl_nl = storm::logic::pctl();
    pctl_nl.setBooleanLiteralFormulasAllowed(false);

    storm::parser::FormulaParser formulaParser(expManager);
    std::shared_ptr<storm::logic::Formula const> formula;

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [G \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl_nl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [X \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl_nl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl_nl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [\"label\" U \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl_nl));

    // Should be out of spec
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [G true]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, pctl_nl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [X true]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, pctl_nl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F true]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, pctl_nl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [\"label\" U true]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, pctl_nl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [true U \"label\"]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, pctl_nl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [true U true]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, pctl_nl));

    // But fine in pctl
    storm::logic::FragmentSpecification pctl = storm::logic::pctl();
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [G true]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [X true]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F true]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [\"label\" U true]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [true U \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl));
    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [true U true]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, pctl));
}

TEST(FragmentCheckerTest, MultiObjective) {
    storm::logic::FragmentChecker checker;
    storm::logic::FragmentSpecification multiobjective = storm::logic::multiObjective();

    storm::parser::FormulaParser formulaParser;
    std::shared_ptr<storm::logic::Formula const> formula;

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("\"label\""));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, multiobjective));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F \"label\"]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, multiobjective));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("multi(R<0.3 [ C ], P<0.6 [(F \"label1\") & G \"label2\"])"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, multiobjective));

    ASSERT_NO_THROW(formula =
                        formulaParser.parseSingleFormulaFromString("Pmax=? [ F multi(R<0.3 [ C ], P<0.6 [F \"label\" & \"label\" & R<=4[F \"label\"]])]"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, multiobjective));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("multi(R<0.3 [ C ], P<0.6 [F \"label\"], R<=4[F \"label\"])"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, multiobjective));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("multi(R<0.3 [ C<=3 ], P<0.6 [F \"label\"], R<=4[F \"label\"])"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, multiobjective));

    ASSERT_NO_THROW(
        formula = formulaParser.parseSingleFormulaFromString("multi(R<0.3 [ C ], P<0.6 [F \"label\" & \"otherlabel\"], P<=4[\"label\" U<=42 \"otherlabel\"])"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, multiobjective));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("multi(P=? [F P<0.5 [F \"label\"]], R<0.3 [ C ] )"));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, multiobjective));
}

TEST(FragmentCheckerTest, LowerBoundedUntil) {
    storm::logic::FragmentChecker checker;
    storm::logic::FragmentSpecification withLower = storm::logic::prctl();
    storm::logic::FragmentSpecification withoutLower = storm::logic::prctl().setLowerBoundedUntilFormulasAllowed(false);

    storm::parser::FormulaParser formulaParser;
    std::shared_ptr<storm::logic::Formula const> formula;

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F<=5 \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, withLower));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, withoutLower));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F>=2 \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, withLower));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, withoutLower));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [F[2,5] \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, withLower));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, withoutLower));

    ASSERT_NO_THROW(formula = formulaParser.parseSingleFormulaFromString("P=? [\"label\" U>=2 \"label\"]"));
    EXPECT_TRUE(checker.conformsToSpecification(*formula, withLower));
    EXPECT_FALSE(checker.conformsToSpecification(*formula, withoutLower));
}
