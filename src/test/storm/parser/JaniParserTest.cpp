#include "storm-config.h"

#include <fstream>
#include <iterator>
#include "test/storm_gtest.h"

#include "storm-parsers/api/model_descriptions.h"
#include "storm-parsers/parser/FormulaParser.h"
#include "storm-parsers/parser/JaniParser.h"
#include "storm/exceptions/InvalidArgumentException.h"
#include "storm/exceptions/InvalidJaniException.h"
#include "storm/expressions/ExpressionManager.h"
#include "storm/io/file.h"
#include "storm/languages/jani/Model.h"
#include "storm/languages/jani/ModelType.h"
#include "storm/languages/jani/Property.h"
#include "storm/logic/Formulas.h"
#include "storm/logic/FragmentSpecification.h"
#include "storm/utility/constants.h"

TEST(JaniParser, DottedVariableInExternalProperty) {
    auto const input = R"({
        "jani-version": 1, "name": "example", "type": "dtmc",
        "variables": [{"name": "sender.s", "type": "int", "initial-value": 0}],
        "automata": [{
            "name": "sender", "locations": [{"name": "l"}], "initial-locations": ["l"],
            "edges": [{"location": "l", "destinations": [{"location": "l"}]}]
        }],
        "system": {"elements": [{"automaton": "sender"}]}
    })";
    auto model = storm::api::parseJaniModelFromString(input).first;
    auto manager = model.getExpressionManager().getSharedPointer();
    storm::parser::FormulaParser parser(manager);
    auto formula = parser.parseSingleFormulaFromString("P=? [F sender.s=2]");
    EXPECT_EQ(std::set<storm::expressions::Variable>{manager->getVariable("sender.s")}, formula->getUsedVariables());
}

TEST(JaniParser, DieExampleTest) {
    std::ifstream file;
    storm::io::openFile(STORM_TEST_RESOURCES_DIR "/dtmc/die_janiproperties.jani", file);
    std::string const testInput{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    ASSERT_FALSE(testInput.empty());

    std::pair<storm::jani::Model, std::vector<storm::jani::Property>> result;
    EXPECT_NO_THROW(result = storm::api::parseJaniModelFromString(testInput));
    EXPECT_EQ(storm::jani::ModelType::DTMC, result.first.getModelType());
    EXPECT_TRUE(result.first.hasGlobalVariable("s"));
    EXPECT_EQ(1ul, result.first.getNumberOfAutomata());

    ASSERT_EQ(12ul, result.second.size());

    // Parse from file vs parse from string
    EXPECT_EQ(storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/dtmc/die_janiproperties.jani").second.size(), result.second.size());

    auto const& conjunction = result.second[2].getRawFormula()->asProbabilityOperatorFormula().getSubformula();
    ASSERT_TRUE(conjunction.isBinaryBooleanPathFormula());

    auto const& disjunction = result.second[3].getRawFormula()->asProbabilityOperatorFormula().getSubformula();
    ASSERT_TRUE(disjunction.isBinaryBooleanPathFormula());

    auto const& negation = result.second[4].getRawFormula()->asProbabilityOperatorFormula().getSubformula();
    ASSERT_TRUE(negation.isUnaryBooleanPathFormula());

    auto const& implication = result.second[5].getRawFormula()->asProbabilityOperatorFormula().getSubformula();
    ASSERT_TRUE(implication.isBinaryBooleanPathFormula());

    auto const& stateConjunction = *result.second[6].getRawFormula();
    ASSERT_TRUE(stateConjunction.isBinaryBooleanStateFormula());

    auto const& weakUntil = result.second[7].getRawFormula()->asProbabilityOperatorFormula().getSubformula();
    ASSERT_TRUE(weakUntil.isWeakUntilFormula());

    auto const& release = result.second[8].getRawFormula()->asProbabilityOperatorFormula().getSubformula();
    ASSERT_TRUE(release.isReleaseFormula());
}

TEST(JaniParser, DieExampleFragmentTest) {
    std::pair<storm::jani::Model, std::vector<storm::jani::Property>> result;
    EXPECT_NO_THROW(result = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/dtmc/die_janiproperties.jani"));
    ASSERT_EQ(12ul, result.second.size());

    auto const& weakUntil = result.second[7].getRawFormula()->asProbabilityOperatorFormula().getSubformula();
    auto const& release = result.second[8].getRawFormula()->asProbabilityOperatorFormula().getSubformula();
    auto const& until = result.second[9].getRawFormula()->asProbabilityOperatorFormula().getSubformula();

    // Weak until
    ASSERT_TRUE(weakUntil.isWeakUntilFormula());
    EXPECT_FALSE(weakUntil.isInFragment(storm::logic::pctl()));
    EXPECT_TRUE(weakUntil.isInFragment(storm::logic::pctlstar()));

    // Release
    ASSERT_TRUE(release.isReleaseFormula());
    EXPECT_FALSE(release.isInFragment(storm::logic::pctl()));
    EXPECT_TRUE(release.isInFragment(storm::logic::pctlstar()));

    // Until
    ASSERT_TRUE(until.isUntilFormula());
    EXPECT_TRUE(until.isInFragment(storm::logic::pctl()));
    EXPECT_TRUE(until.isInFragment(storm::logic::pctlstar()));
}

TEST(JaniParser, DieArrayExampleTest) {
    std::pair<storm::jani::Model, std::vector<storm::jani::Property>> result;
    EXPECT_NO_THROW(result = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/dtmc/die_array.jani"));
    EXPECT_EQ(storm::jani::ModelType::DTMC, result.first.getModelType());
    EXPECT_TRUE(result.first.containsArrayVariables());
    EXPECT_TRUE(result.first.hasGlobalVariable("sd"));
    EXPECT_EQ(1ul, result.first.getNumberOfAutomata());
}

TEST(JaniParser, FTWCTest) {
    std::pair<storm::jani::Model, std::vector<storm::jani::Property>> result;
    EXPECT_NO_THROW(result = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/ma/ftwc.jani"));
    EXPECT_EQ(storm::jani::ModelType::MA, result.first.getModelType());
    EXPECT_TRUE(result.first.containsArrayVariables());
    EXPECT_TRUE(result.first.hasGlobalVariable("workstations_up"));
    EXPECT_TRUE(result.first.hasGlobalVariable("workstations_up"));
    EXPECT_EQ(6ul, result.first.getNumberOfAutomata());
    EXPECT_TRUE(result.first.getAutomaton("Switch").hasVariable("id"));
    EXPECT_TRUE(result.first.getAutomaton("Switch_1").hasVariable("id"));
    EXPECT_TRUE(result.first.getAutomaton("Workstation").hasVariable("id"));
    EXPECT_TRUE(result.first.getAutomaton("Workstation_1").hasVariable("id"));
    EXPECT_TRUE(result.first.getAutomaton(1).hasVariable("id"));
}

TEST(JaniParser, DieArrayNestedExampleTest) {
    std::pair<storm::jani::Model, std::vector<storm::jani::Property>> result;
    EXPECT_NO_THROW(result = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/dtmc/die_array_nested.jani"));
    EXPECT_EQ(storm::jani::ModelType::DTMC, result.first.getModelType());
    EXPECT_TRUE(result.first.containsArrayVariables());
    EXPECT_TRUE(result.first.hasGlobalVariable("sd"));
    EXPECT_EQ(1ul, result.first.getNumberOfAutomata());
}

TEST(JaniParser, UnassignedVariablesTest) {
    std::pair<storm::jani::Model, std::vector<storm::jani::Property>> result;
    EXPECT_NO_THROW(result = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/mdp/unassigned-variables.jani"));
    EXPECT_EQ(storm::jani::ModelType::MDP, result.first.getModelType());
    EXPECT_TRUE(result.first.hasConstant("c"));
    EXPECT_EQ(2ul, result.first.getNumberOfAutomata());
}

TEST(JaniParser, TrigonometryAndTranscendentalNumbersTest) {
    std::pair<storm::jani::Model, std::vector<storm::jani::Property>> result;
    EXPECT_NO_THROW(result = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/dtmc/test_trigonometry.jani"));
    auto& model = result.first;
    auto& properties = result.second;
    EXPECT_EQ(storm::jani::ModelType::DTMC, model.getModelType());
    EXPECT_EQ(model.getNumberOfAutomata(), 1U);
    EXPECT_EQ(properties.size(), 2U);
    EXPECT_NO_THROW(model.substitute({}, true));
}

TEST(JaniParser, MultiobjectiveTest) {
    std::pair<storm::jani::Model, std::vector<storm::jani::Property>> result;
    EXPECT_NO_THROW(result = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/mdp/multiobj_consensus2_3_2.jani"));
    auto& model = result.first;
    EXPECT_EQ(storm::jani::ModelType::MDP, model.getModelType());
    auto& properties = result.second;
    ASSERT_EQ(properties.size(), 6U);
    for (size_t i = 0; i < properties.size(); ++i) {
        auto const& f = properties[i].getRawFormula();
        ASSERT_TRUE(f->isMultiObjectiveFormula()) << "Property #" << i << ": " << *f;
        // First three formulas are tradeoff, last three are lexicographic
        EXPECT_EQ(i < 3, f->asMultiObjectiveFormula().isTradeoff()) << "Property #" << i << ": " << *f;
        EXPECT_EQ(i >= 3, f->asMultiObjectiveFormula().isLexicographic()) << "Property #" << i << ": " << *f;
        // Formulas #0 and #3 have Boolean results
        EXPECT_EQ(i == 0 || i == 3, f->asMultiObjectiveFormula().hasQualitativeResult()) << "Property #" << i << ": " << *f;
        // Formulas #2 and #5 have multi-dimensional results
        EXPECT_EQ(i == 2 || i == 5, f->asMultiObjectiveFormula().hasMultiDimensionalResult()) << "Property #" << i << ": " << *f;
    }
}

TEST(JaniParser, IntegerLiteralsBeyond64BitsTest) {
    // 2^63 - 1 is an integer; the larger literals exceed Storm's signed 64-bit integer range and stay exact as rationals.
    std::string const testInput = R"({
        "jani-version": 1, "name": "big", "type": "dtmc", "features": [], "actions": [], "variables": [], "properties": [],
        "constants": [
            {"name": "small", "type": "int", "value": 9223372036854775807},
            {"name": "large", "type": "real", "value": 10000000000000000239},
            {"name": "larger", "type": "real", "value": 18446744073709551617},
            {"name": "p", "type": "real", "value": {"op": "/", "left": 1, "right": 10000000000000000239}}
        ],
        "automata": [{"name": "a", "locations": [{"name": "l"}], "initial-locations": ["l"], "edges": []}],
        "system": {"elements": [{"automaton": "a"}]}
    })";
    std::pair<storm::jani::Model, std::vector<storm::jani::Property>> result;
    ASSERT_NO_THROW(result = storm::api::parseJaniModelFromString(testInput));
    auto const& model = result.first;
    auto value = [&model](std::string const& name) { return model.getConstant(name).getExpression(); };
    EXPECT_TRUE(value("small").hasIntegerType());
    EXPECT_EQ(9223372036854775807ll, value("small").evaluateAsInt());
    auto rational = [](std::string const& number) { return storm::utility::convertNumber<storm::RationalNumber>(number); };
    EXPECT_EQ(rational("10000000000000000239"), value("large").evaluateAsRational());
    EXPECT_EQ(rational("18446744073709551617"), value("larger").evaluateAsRational());
    EXPECT_EQ(rational("1/10000000000000000239"), value("p").evaluateAsRational());
}

namespace {
// Parses the given property expression in a small model over s and the reward r. Throws if the parser drops the property.
std::shared_ptr<storm::logic::Formula const> parseFormulaInCoinModel(std::string const& expression) {
    std::string const input = R"({
        "jani-version": 1, "name": "coin", "type": "dtmc", "features": [], "actions": [],
        "variables": [
            {"name": "s", "type": {"kind": "bounded", "base": "int", "lower-bound": 0, "upper-bound": 1}, "initial-value": 0},
            {"name": "r", "type": "real", "transient": true, "initial-value": 0}
        ],
        "properties": [{"name": "p", "expression": {"op": "filter", "fun": "values", "states": {"op": "initial"}, "values": )" +
                              expression + R"(}}],
        "automata": [{"name": "a", "locations": [{"name": "l"}], "initial-locations": ["l"], "edges": []}],
        "system": {"elements": [{"automaton": "a"}]}
    })";
    auto properties = storm::api::parseJaniModelFromString(input).second;
    STORM_LOG_THROW(properties.size() == 1, storm::exceptions::InvalidJaniException, "Property was dropped.");
    return properties.front().getRawFormula();
}
}  // namespace

TEST(JaniParser, OperatorsWithoutDirectionTest) {
    // As in PRISM properties, operators do not need an optimization direction.
    std::string const goal = R"({"op": "=", "left": "s", "right": 1})";
    std::string const probability = R"("exp": {"op": "U", "left": true, "right": )" + goal + "}";
    std::string const reward = R"("exp": "r", "accumulate": ["steps"], "reach": )" + goal;
    std::string const steadyState = R"("exp": )" + goal;

    for (auto const& [op, arguments] : std::map<std::string, std::string>({{"P", probability}, {"E", reward}, {"S", steadyState}})) {
        auto query = parseFormulaInCoinModel(R"({"op": ")" + op + R"(", )" + arguments + "}");
        ASSERT_TRUE(query->isOperatorFormula()) << op;
        EXPECT_FALSE(query->asOperatorFormula().hasOptimalityType()) << *query;
        EXPECT_FALSE(query->asOperatorFormula().hasBound()) << *query;

        auto comparison = parseFormulaInCoinModel(R"({"op": "≥", "left": {"op": ")" + op + R"(", )" + arguments + R"(}, "right": 0.25})");
        ASSERT_TRUE(comparison->isOperatorFormula()) << op;
        EXPECT_FALSE(comparison->asOperatorFormula().hasOptimalityType()) << *comparison;
        ASSERT_TRUE(comparison->asOperatorFormula().hasBound()) << *comparison;
        EXPECT_EQ(storm::logic::ComparisonType::GreaterEqual, comparison->asOperatorFormula().getComparisonType()) << *comparison;

        auto minimum = parseFormulaInCoinModel(R"({"op": ")" + op + R"(min", )" + arguments + "}");
        ASSERT_TRUE(minimum->asOperatorFormula().hasOptimalityType()) << *minimum;
        EXPECT_EQ(storm::solver::OptimizationDirection::Minimize, minimum->asOperatorFormula().getOptimalityType()) << *minimum;
        auto maximum = parseFormulaInCoinModel(R"({"op": ")" + op + R"(max", )" + arguments + "}");
        ASSERT_TRUE(maximum->asOperatorFormula().hasOptimalityType()) << *maximum;
        EXPECT_EQ(storm::solver::OptimizationDirection::Maximize, maximum->asOperatorFormula().getOptimalityType()) << *maximum;
    }

    // Comparing a probability with 1 is supported.
    auto almostSure = parseFormulaInCoinModel(R"({"op": "=", "left": {"op": "P", )" + probability + R"(}, "right": 1})");
    ASSERT_TRUE(almostSure->isProbabilityOperatorFormula());
    EXPECT_EQ(storm::logic::ComparisonType::GreaterEqual, almostSure->asOperatorFormula().getComparisonType());
}

TEST(JaniParser, BoundOnTheLeftTest) {
    using storm::logic::ComparisonType;
    std::string const goal = R"({"op": "=", "left": "s", "right": 1})";
    std::map<std::string, std::string> const operators = {{"P", R"("exp": {"op": "U", "left": true, "right": )" + goal + "}"},
                                                          {"E", R"("exp": "r", "accumulate": ["steps"], "reach": )" + goal},
                                                          {"S", R"("exp": )" + goal}};
    auto parseComparison = [](std::string const& comparison, std::string const& left, std::string const& right) {
        return parseFormulaInCoinModel(R"({"op": ")" + comparison + R"(", "left": )" + left + R"(, "right": )" + right + "}");
    };

    for (auto const& [op, arguments] : operators) {
        for (std::string const direction : {"", "min", "max"}) {
            std::string const operand = R"({"op": ")" + op + direction + R"(", )" + arguments + "}";
            auto check = [&](std::string const& comparison, std::string const& bound, ComparisonType boundOnLeft, ComparisonType boundOnRight) {
                auto left = parseComparison(comparison, bound, operand);
                ASSERT_TRUE(left->isOperatorFormula() && left->asOperatorFormula().hasBound()) << *left;
                EXPECT_EQ(boundOnLeft, left->asOperatorFormula().getComparisonType()) << bound << comparison << op << direction << " is parsed as " << *left;
                EXPECT_EQ(!direction.empty(), left->asOperatorFormula().hasOptimalityType()) << *left;
                auto right = parseComparison(comparison, operand, bound);
                ASSERT_TRUE(right->isOperatorFormula() && right->asOperatorFormula().hasBound()) << *right;
                EXPECT_EQ(boundOnRight, right->asOperatorFormula().getComparisonType()) << op << direction << comparison << bound << " is parsed as " << *right;
            };
            // The formula has the bound on the right, so a bound on the left mirrors the comparison.
            check("≤", "0.25", ComparisonType::GreaterEqual, ComparisonType::LessEqual);
            check("<", "0.25", ComparisonType::Greater, ComparisonType::Less);
            check("≥", "0.25", ComparisonType::LessEqual, ComparisonType::GreaterEqual);
            check(">", "0.25", ComparisonType::Less, ComparisonType::Greater);
            // Equality is symmetric. It is supported for 0, and for a probability also for 1.
            check("=", "0", ComparisonType::LessEqual, ComparisonType::LessEqual);
            check("≠", "0", ComparisonType::Greater, ComparisonType::Greater);
            if (op == "P") {
                check("=", "1", ComparisonType::GreaterEqual, ComparisonType::GreaterEqual);
                check("≠", "1", ComparisonType::Less, ComparisonType::Less);
            }
        }
    }
}
