#include "storm-config.h"
#include "test/storm_gtest.h"

#include "storm-parsers/parser/PrismParser.h"
#include "storm/expressions/ExpressionManager.h"
#include "storm/languages/jani/Model.h"
#include "storm/utility/solver.h"
#include "test/SmtSolverTestUtils.h"

namespace {

class JaniModelFlattenTest : public ::testing::TestWithParam<storm::solver::SmtSolverType> {
   protected:
    void flattenAndCheck(std::string const& path, uint64_t expectedNumberOfEdges) const {
        storm::prism::Program program;
        ASSERT_NO_THROW(program = storm::parser::PrismParser::parse(path));
        storm::jani::Model janiModel = program.toJani();

        auto smtSolverFactory = storm::test::smtSolverFactory(GetParam());
        janiModel.substituteFunctions();
        ASSERT_NO_THROW(janiModel = janiModel.flattenComposition(smtSolverFactory));
        EXPECT_EQ(1ull, janiModel.getNumberOfAutomata());
        EXPECT_EQ(expectedNumberOfEdges, janiModel.getAutomaton(0).getNumberOfEdges());
    }
};

}  // namespace

TEST_P(JaniModelFlattenTest, Leader) {
    flattenAndCheck(STORM_TEST_RESOURCES_DIR "/mdp/leader3.nm", 74ull);
}

TEST_P(JaniModelFlattenTest, Wlan) {
    flattenAndCheck(STORM_TEST_RESOURCES_DIR "/mdp/wlan0_collide.nm", 179ull);
}

TEST_P(JaniModelFlattenTest, Csma) {
    flattenAndCheck(STORM_TEST_RESOURCES_DIR "/mdp/csma2_2.nm", 70ull);
}

STORM_EXPENSIVE_TEST_P(JaniModelFlattenTest, Firewire) {
    flattenAndCheck(STORM_TEST_RESOURCES_DIR "/mdp/firewire.nm", 5024ull);
}

TEST_P(JaniModelFlattenTest, Coin) {
    flattenAndCheck(STORM_TEST_RESOURCES_DIR "/mdp/coin2.nm", 13ull);
}

TEST_P(JaniModelFlattenTest, Dice) {
    flattenAndCheck(STORM_TEST_RESOURCES_DIR "/mdp/two_dice.nm", 16ull);
}

INSTANTIATE_TEST_SUITE_P(SmtSolvers, JaniModelFlattenTest, ::testing::ValuesIn(storm::test::smtSolversUnderTest()), storm::test::smtSolverName);
// The suite is empty if no SMT solver was compiled in.
GTEST_ALLOW_UNINSTANTIATED_PARAMETERIZED_TEST(JaniModelFlattenTest);

TEST(JaniAutomatonTest, AddEdgeKeepsEdgesSorted) {
    auto manager = std::make_shared<storm::expressions::ExpressionManager>();
    storm::jani::Automaton automaton("automaton", manager->declareIntegerVariable("location"));
    automaton.addLocation(storm::jani::Location("l0"));
    automaton.addLocation(storm::jani::Location("l1"));

    // The color stores when an edge was added.
    for (uint64_t i = 0; i < 200; ++i) {
        auto templateEdge = std::make_shared<storm::jani::TemplateEdge>(manager->boolean(true));
        storm::jani::Edge edge(i % 2, (i * 7) % 5, boost::none, templateEdge, std::vector<std::pair<uint64_t, storm::expressions::Expression>>());
        edge.setColor(i);
        automaton.addEdge(edge);
    }

    // Edges are ordered by location, then by action and then by the time they were added.
    auto const& edges = automaton.getEdges();
    ASSERT_EQ(200ull, edges.size());
    auto key = [](storm::jani::Edge const& edge) { return std::make_tuple(edge.getSourceLocationIndex(), edge.getActionIndex(), edge.getColor()); };
    for (uint64_t i = 1; i < edges.size(); ++i) {
        EXPECT_LT(key(edges[i - 1]), key(edges[i]));
    }
    EXPECT_EQ(100, automaton.getEdgesFromLocation(0).end() - automaton.getEdgesFromLocation(0).begin());
}
