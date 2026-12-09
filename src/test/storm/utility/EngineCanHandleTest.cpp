#include "storm-config.h"
#include "test/storm_gtest.h"

#include "storm-parsers/parser/FormulaParser.h"
#include "storm-parsers/parser/PrismParser.h"
#include "storm/adapters/IntervalAdapter.h"
#include "storm/adapters/RationalFunctionAdapter.h"
#include "storm/adapters/RationalNumberAdapter.h"
#include "storm/languages/SymbolicModelDescription.h"
#include "storm/languages/jani/Property.h"
#include "storm/languages/prism/Program.h"
#include "storm/utility/Engine.h"

namespace {

using storm::utility::Engine;

// Expected results of storm::utility::canHandle for the sparse, dd-to-sparse, dd and hybrid engines (in this order).
struct Support {
    bool sparse;
    bool ddSparse;
    bool dd;
    bool hybrid;
};

class EngineCanHandleTest : public ::testing::Test {
   protected:
    void SetUp() override {
#ifndef STORM_HAVE_SYLVAN
        GTEST_SKIP() << "Library Sylvan not available.";
#endif
    }

    static storm::languages::SymbolicModelDescription parse(std::string file, bool prismCompatibility = false) {
        return storm::languages::SymbolicModelDescription(storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR + file, prismCompatibility));
    }

    template<typename ValueType>
    static bool canHandle(Engine engine, storm::languages::SymbolicModelDescription const& modelDescription, std::string const& propertyString) {
        return storm::utility::canHandle<ValueType>(engine, storm::parser::FormulaParser(modelDescription.asPrismProgram()).parseFromString(propertyString),
                                                    modelDescription);
    }

    template<typename ValueType>
    static void expectSupport(storm::languages::SymbolicModelDescription const& modelDescription, std::string const& propertyString, Support expected) {
        std::vector<storm::jani::Property> properties = storm::parser::FormulaParser(modelDescription.asPrismProgram()).parseFromString(propertyString);
        EXPECT_EQ(expected.sparse, storm::utility::canHandle<ValueType>(Engine::Sparse, properties, modelDescription))
            << "sparse engine, property " << propertyString;
        EXPECT_EQ(expected.ddSparse, storm::utility::canHandle<ValueType>(Engine::DdSparse, properties, modelDescription))
            << "dd-to-sparse engine, property " << propertyString;
        EXPECT_EQ(expected.dd, storm::utility::canHandle<ValueType>(Engine::Dd, properties, modelDescription)) << "dd engine, property " << propertyString;
        EXPECT_EQ(expected.hybrid, storm::utility::canHandle<ValueType>(Engine::Hybrid, properties, modelDescription))
            << "hybrid engine, property " << propertyString;
    }
};

}  // namespace

TEST_F(EngineCanHandleTest, Dtmc) {
    auto const program = parse("/dtmc/die.pm");
    expectSupport<double>(program, "P=? [F \"one\"]", {true, true, true, true});
    expectSupport<double>(program, "P=? [F<=5 \"one\"]", {true, true, true, true});
    expectSupport<double>(program, "R{\"coin_flips\"}=? [C<=5]", {true, true, true, true});
    // Lower step bounds are only supported by the sparse model checker.
    expectSupport<double>(program, "P=? [F>=2 \"one\"]", {true, true, false, false});
    expectSupport<double>(program, "P=? [F[2,5] \"one\"]", {true, true, false, false});
    expectSupport<double>(program, "P=? [!\"two\" U>=2 \"one\"]", {true, true, false, false});
    // Long-run average probabilities are supported by the hybrid but not by the dd model checker.
    expectSupport<double>(program, "LRA=? [\"one\"]", {true, true, false, true});
    // Discounted, reward-bounded and LTL properties are only supported by the sparse model checker.
    expectSupport<double>(program, "R{\"coin_flips\"}=? [Cdiscount=9/10]", {true, true, false, false});
    expectSupport<double>(program, "R{\"coin_flips\"}=? [C<5discount=9/10]", {true, true, false, false});
    expectSupport<double>(program, "P=? [F{\"coin_flips\"}<=3 \"one\"]", {true, true, false, false});
    expectSupport<double>(program, "P=? [F G \"one\"]", {true, true, false, false});

    // Exploration only supports unbounded reachability.
    EXPECT_TRUE(canHandle<double>(Engine::Exploration, program, "P=? [F \"one\"]"));
    EXPECT_FALSE(canHandle<double>(Engine::Exploration, program, "P=? [F<=5 \"one\"]"));
    EXPECT_FALSE(canHandle<double>(Engine::Exploration, program, "R{\"coin_flips\"}=? [F \"done\"]"));
}

TEST_F(EngineCanHandleTest, ExactDtmc) {
    auto const program = parse("/dtmc/die.pm");
    expectSupport<storm::RationalNumber>(program, "P=? [F \"one\"]", {true, true, true, true});
    expectSupport<storm::RationalNumber>(program, "P=? [F>=2 \"one\"]", {true, true, false, false});
    // Exact solving of discounted total rewards is not supported, discounted cumulative rewards are.
    expectSupport<storm::RationalNumber>(program, "R{\"coin_flips\"}=? [Cdiscount=9/10]", {false, false, false, false});
    expectSupport<storm::RationalNumber>(program, "R{\"coin_flips\"}=? [C<5discount=9/10]", {true, true, false, false});

    EXPECT_FALSE(canHandle<storm::RationalNumber>(Engine::Exploration, program, "P=? [F \"one\"]"));
    EXPECT_FALSE(canHandle<storm::RationalNumber>(Engine::AbstractionRefinement, program, "P=? [F \"one\"]"));
}

TEST_F(EngineCanHandleTest, ParametricDtmc) {
    auto const program = parse("/pdtmc/parametric_die.pm");
    expectSupport<storm::RationalFunction>(program, "P=? [F \"one\"]", {true, true, true, true});
    expectSupport<storm::RationalFunction>(program, "P=? [F>=2 \"one\"]", {true, true, false, false});
    // Discounted and reward-bounded properties are not supported for parametric models.
    expectSupport<storm::RationalFunction>(program, "R{\"coin_flips\"}=? [Cdiscount=9/10]", {false, false, false, false});
    expectSupport<storm::RationalFunction>(program, "R{\"coin_flips\"}=? [C<5discount=9/10]", {false, false, false, false});
    expectSupport<storm::RationalFunction>(program, "P=? [F{\"coin_flips\"}<=3 \"one\"]", {false, false, false, false});

    EXPECT_FALSE(canHandle<storm::RationalFunction>(Engine::Exploration, program, "P=? [F \"one\"]"));
    EXPECT_FALSE(canHandle<storm::RationalFunction>(Engine::AbstractionRefinement, program, "P=? [F \"one\"]"));
}

TEST_F(EngineCanHandleTest, Mdp) {
    auto const program = parse("/mdp/two_dice.nm");
    expectSupport<double>(program, "Pmax=? [F \"two\"]", {true, true, true, true});
    expectSupport<double>(program, "Pmin=? [F<=5 \"two\"]", {true, true, true, true});
    expectSupport<double>(program, "Pmax=? [F>=2 \"two\"]", {true, true, false, false});
    expectSupport<double>(program, "Pmax=? [F[2,5] \"two\"]", {true, true, false, false});
    // Long-run average probabilities are not supported by the hybrid and dd model checkers for MDPs.
    expectSupport<double>(program, "LRAmax=? [\"two\"]", {true, true, false, false});
    // Multi-objective queries are supported by the sparse and hybrid model checkers.
    expectSupport<double>(program, "multi(Pmax=? [F \"two\"], Pmax=? [F \"three\"])", {true, true, false, true});
    expectSupport<double>(program, "R{\"coinflips\"}max=? [Cdiscount=9/10]", {true, true, false, false});

    // Parametric MDPs are not supported by any engine.
    expectSupport<storm::RationalFunction>(program, "Pmax=? [F \"two\"]", {false, false, false, false});
}

TEST_F(EngineCanHandleTest, ExactMdp) {
    auto const program = parse("/mdp/two_dice.nm");
    expectSupport<storm::RationalNumber>(program, "Pmax=? [F \"two\"]", {true, true, true, true});
    expectSupport<storm::RationalNumber>(program, "R{\"coinflips\"}max=? [Cdiscount=9/10]", {false, false, false, false});
    expectSupport<storm::RationalNumber>(program, "R{\"coinflips\"}max=? [C<5discount=9/10]", {true, true, false, false});
}

TEST_F(EngineCanHandleTest, UnboundedMdp) {
    // Only the explicit model builder supports unbounded variables.
    auto const program = parse("/mdp/unbounded.nm");
    expectSupport<double>(program, "Pmax=? [F x>1]", {true, false, false, false});
}

TEST_F(EngineCanHandleTest, Ctmc) {
    auto const program = parse("/ctmc/cluster2.sm", true);
    // The dd engine does not support checking CTMCs. The hybrid model checker supports lower time bounds on CTMCs.
    expectSupport<double>(program, "P=? [F \"minimum\"]", {true, true, false, true});
    expectSupport<double>(program, "P=? [F<=1.5 \"minimum\"]", {true, true, false, true});
    expectSupport<double>(program, "P=? [F[1,2] \"minimum\"]", {true, true, false, true});
    expectSupport<double>(program, "P=? [F>=1 \"minimum\"]", {true, true, false, true});
    expectSupport<double>(program, "LRA=? [\"minimum\"]", {true, true, false, true});
    expectSupport<double>(program, "R{\"num_repairs\"}=? [C<=1.5]", {true, true, false, true});

    // Time-bounded properties require exponentials, which exact numbers do not support.
    expectSupport<storm::RationalNumber>(program, "P=? [F \"minimum\"]", {true, true, false, true});
    expectSupport<storm::RationalNumber>(program, "P=? [F<=1.5 \"minimum\"]", {false, false, false, false});
    expectSupport<storm::RationalNumber>(program, "R{\"num_repairs\"}=? [C<=1.5]", {false, false, false, false});
}

TEST_F(EngineCanHandleTest, MarkovAutomaton) {
    auto const program = parse("/ma/server.ma");
    EXPECT_TRUE(canHandle<double>(Engine::Sparse, program, "Pmax=? [F \"error\"]"));
    EXPECT_TRUE(canHandle<double>(Engine::Sparse, program, "Pmax=? [F<=1 \"error\"]"));
    EXPECT_TRUE(canHandle<double>(Engine::Sparse, program, "LRAmax=? [\"error\"]"));
    EXPECT_TRUE(canHandle<double>(Engine::Sparse, program, "Pmax=? [F[1,2] \"error\"]"));

    // The following two fail later in the model checker
    EXPECT_TRUE(canHandle<double>(Engine::Sparse, program, "Pmax=? [!\"processB\" U[1,2] \"error\"]"));
    EXPECT_TRUE(canHandle<double>(Engine::Sparse, program, "Pmax=? [F>=1 \"error\"]"));

    // The sparse model checker supports MAs, but the dd model builder cannot build PRISM MAs.
    EXPECT_FALSE(canHandle<double>(Engine::DdSparse, program, "Pmax=? [F \"error\"]"));
    EXPECT_FALSE(canHandle<double>(Engine::Dd, program, "Pmax=? [F \"error\"]"));
    EXPECT_FALSE(canHandle<double>(Engine::Exploration, program, "Pmax=? [F \"error\"]"));
    EXPECT_FALSE(canHandle<double>(Engine::AbstractionRefinement, program, "Pmax=? [F \"error\"]"));
    // Exact numbers do not support time bounds on Markov automata.
    EXPECT_TRUE(canHandle<storm::RationalNumber>(Engine::Sparse, program, "Pmax=? [F \"error\"]"));
    EXPECT_FALSE(canHandle<storm::RationalNumber>(Engine::Sparse, program, "Pmax=? [F<=1 \"error\"]"));
}

TEST_F(EngineCanHandleTest, IntervalDtmc) {
    auto const program = parse("/idtmc/brp-32-2-intervals.pm");
    // Interval models are only supported by the explicit model builder and the sparse model checker.
    expectSupport<storm::Interval>(program, "P=? [F \"error\"]", {true, false, false, false});
    expectSupport<storm::Interval>(program, "P=? [F<=5 \"error\"]", {true, false, false, false});
    expectSupport<storm::RationalInterval>(program, "P=? [F \"error\"]", {true, false, false, false});
    expectSupport<storm::Interval>(program, "LRA=? [\"error\"]", {false, false, false, false});
    expectSupport<storm::Interval>(program, "R=? [C]", {false, false, false, false});
    expectSupport<storm::Interval>(program, "R=? [I=1]", {false, false, false, false});
    // Programs with interval updates can only be built with an interval value type.
    expectSupport<double>(program, "P=? [F \"error\"]", {false, false, false, false});
}

TEST_F(EngineCanHandleTest, IntervalMdp) {
    auto const program = parse("/imdp/robot.prism");
    expectSupport<storm::Interval>(program, "Pmax=? [F \"goal2\"]", {true, false, false, false});
    expectSupport<storm::RationalInterval>(program, "Pmax=? [F \"goal2\"]", {true, false, false, false});
    expectSupport<storm::Interval>(program, "LRAmax=? [\"goal2\"]", {false, false, false, false});
    // Total rewards are supported for interval MDPs, but not for interval DTMCs.
    expectSupport<storm::Interval>(program, "R{\"time\"}max=? [C]", {true, false, false, false});
    expectSupport<storm::Interval>(program, "R{\"time\"}max=? [I=1]", {false, false, false, false});
    // Programs with interval updates can only be built with an interval value type.
    expectSupport<double>(program, "Pmax=? [F \"goal2\"]", {false, false, false, false});
}

TEST_F(EngineCanHandleTest, Pomdp) {
    auto const program = parse("/pomdp/simple.prism");
    expectSupport<double>(program, "Pmax=? [F \"goal\"]", {false, false, false, false});
}

TEST_F(EngineCanHandleTest, UnsupportedModelType) {
    // PTAs are not supported by any engine.
    std::string const ptaProgram = R"(pta
module main
    s : [0..1] init 0;
    [] s=0 -> (s'=1);
endmodule
label "a" = s=1;
)";
    storm::languages::SymbolicModelDescription const program(storm::parser::PrismParser::parseFromString(ptaProgram, "pta"));
    EXPECT_FALSE(program.hasSupportedModelType());
    expectSupport<double>(program, "Pmax=? [F \"a\"]", {false, false, false, false});
    EXPECT_FALSE(canHandle<double>(Engine::Exploration, program, "Pmax=? [F \"a\"]"));
    EXPECT_FALSE(canHandle<double>(Engine::AbstractionRefinement, program, "Pmax=? [F \"a\"]"));
    expectSupport<storm::RationalNumber>(program, "Pmax=? [F \"a\"]", {false, false, false, false});
    expectSupport<storm::RationalFunction>(program, "Pmax=? [F \"a\"]", {false, false, false, false});
}
