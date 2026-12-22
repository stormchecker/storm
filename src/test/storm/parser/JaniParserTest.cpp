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

TEST(JaniParser, ConditionalPropertiesTest) {
    std::pair<storm::jani::Model, std::vector<storm::jani::Property>> result;
    EXPECT_NO_THROW(result = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/dtmc/test_conditional.jani"));
    auto& model = result.first;
    EXPECT_EQ(storm::jani::ModelType::DTMC, model.getModelType());
    EXPECT_TRUE(model.getModelFeatures().hasConditionalProperties());
    auto const& properties = result.second;
    ASSERT_EQ(properties.size(), 7U);

    EXPECT_FALSE(properties[0].getRawFormula()->asProbabilityOperatorFormula().getSubformula().isConditionalProbabilityFormula());

    auto const& pr1 = properties[1].getRawFormula()->asProbabilityOperatorFormula();
    ASSERT_TRUE(pr1.getSubformula().isConditionalProbabilityFormula());
    EXPECT_TRUE(pr1.getSubformula().asConditionalFormula().getSubformula().isEventuallyFormula());
    EXPECT_TRUE(pr1.getSubformula().asConditionalFormula().getConditionFormula().isEventuallyFormula());

    auto const& pr2 = properties[2].getRawFormula()->asProbabilityOperatorFormula();
    ASSERT_TRUE(pr2.getSubformula().isConditionalProbabilityFormula());
    EXPECT_TRUE(pr2.getSubformula().asConditionalFormula().getSubformula().isEventuallyFormula());
    EXPECT_TRUE(pr2.getSubformula().asConditionalFormula().getConditionFormula().isEventuallyFormula());

    EXPECT_FALSE(properties[3].getRawFormula()->asRewardOperatorFormula().getSubformula().isConditionalRewardFormula());

    auto const& rw1 = properties[4].getRawFormula()->asRewardOperatorFormula();
    ASSERT_TRUE(rw1.getSubformula().isConditionalRewardFormula());
    EXPECT_TRUE(rw1.getSubformula().asConditionalFormula().getSubformula().isEventuallyFormula());
    EXPECT_TRUE(rw1.getSubformula().asConditionalFormula().getConditionFormula().isEventuallyFormula());

    auto const& rw2 = properties[5].getRawFormula()->asRewardOperatorFormula();
    ASSERT_TRUE(rw2.getSubformula().isConditionalRewardFormula());
    EXPECT_TRUE(rw2.getSubformula().asConditionalFormula().getSubformula().isEventuallyFormula());
    EXPECT_TRUE(rw2.getSubformula().asConditionalFormula().getConditionFormula().isEventuallyFormula());

    auto const& bd1 = properties[6].getRawFormula()->asProbabilityOperatorFormula();
    EXPECT_TRUE(bd1.hasBound());
    EXPECT_TRUE(bd1.getSubformula().isConditionalProbabilityFormula());
    EXPECT_TRUE(bd1.getSubformula().asConditionalFormula().getSubformula().isEventuallyFormula());
    EXPECT_TRUE(bd1.getSubformula().asConditionalFormula().getConditionFormula().isEventuallyFormula());
}

TEST(JaniParser, ConditionalPropertiesOperatorsTest) {
    auto parse = [](std::string const& operatorMembers) {
        std::string const input = R"({
            "jani-version": 1, "name": "conditional", "type": "dtmc", "features": ["conditional-properties", "state-exit-rewards"],
            "variables": [{"name": "b", "type": "bool", "initial-value": false},
                          {"name": "r", "type": "real", "transient": true, "initial-value": 0}],
            "automata": [{"name": "a", "locations": [{"name": "l", "transient-values": [{"ref": "r", "value": 1}]}], "initial-locations": ["l"], "edges": []}],
            "system": {"elements": [{"automaton": "a"}]},
            "properties": [{"name": "p", "expression": {"op": "filter", "fun": "values", "states": {"op": "initial"}, "values": {
                "condition": {"op": "F", "exp": "b"}, )" +
                                  operatorMembers + "}}}]}";
        return storm::api::parseJaniModelFromString(input);
    };

    std::vector<std::pair<std::string, std::string>> const conditionalRewards = {
        {R"("op": "Emin", "exp": "r", "accumulate": ["exit", "steps"], "reach": {"op": "¬", "exp": "b"})", R"(R{"r"}min=? [F !b || F b])"},
        {R"("op": "Emin", "exp": "r", "accumulate": ["exit", "steps"])", R"(R{"r"}min=? [C || F b])"},
        {R"("op": "Emin", "exp": "r", "step-instant": 1)", R"(R{"r"}min=? [I=1 || F b])"},
        {R"("op": "Emin", "exp": "r", "accumulate": ["exit", "steps"], "step-instant": 1)", R"(R{"r"}min=? [Csteps<=1 || F b])"},
        {R"("op": "Emin", "exp": "r", "time-instant": 1)", R"(R{"r"}min=? [I=1 || F b])"},
        {R"("op": "Emin", "exp": "r", "accumulate": ["exit", "steps"], "time-instant": 1)", R"(R{"r"}min=? [C<=1 || F b])"},
        {R"("op": "Emin", "exp": "r", "accumulate": ["exit", "steps"], "reward-instants": [{"exp": "r", "accumulate": ["exit", "steps"], "instant": 1}])",
         R"(R{"r"}min=? [Crew{"r"}<=1 || F b])"},
    };
    for (auto const& [members, prismFormula] : conditionalRewards) {
        std::pair<storm::jani::Model, std::vector<storm::jani::Property>> result;
        ASSERT_NO_THROW(result = parse(members)) << members;
        ASSERT_EQ(1ull, result.second.size()) << members;
        storm::parser::FormulaParser formulaParser(result.first.getManager().shared_from_this());
        EXPECT_EQ(formulaParser.parseSingleFormulaFromString(prismFormula)->toString(), result.second.front().getRawFormula()->toString()) << members;
    }

    // PRISM syntax can neither express reward accumulations nor distinguish step and time instants.
    for (std::string const members : {"", R"("reach": "b", )", R"("step-instant": 1, )", R"("time-instant": 1, )",
                                      R"("reward-instants": [{"exp": "r", "accumulate": ["exit", "steps"], "instant": 1}], )"}) {
        auto formula = parse(R"("op": "Emin", "exp": "r", )" + members + R"("accumulate": ["steps"])").second.at(0).getRawFormula();
        EXPECT_NE(std::string::npos, formula->toString().find("[steps]")) << *formula;
    }
    auto isStepBounded = [&parse](std::string const& instant) {
        auto formula = parse(R"("op": "Emin", "exp": "r", ")" + instant + R"(": 1)").second.at(0).getRawFormula();
        return formula->asRewardOperatorFormula().getSubformula().asConditionalFormula().getSubformula().asInstantaneousRewardFormula().isStepBounded();
    };
    EXPECT_TRUE(isStepBounded("step-instant"));
    EXPECT_FALSE(isStepBounded("time-instant"));

    // Valid but unsupported properties are skipped, the model remains usable.
    EXPECT_TRUE(parse(R"("op": "Emin", "exp": 1, "accumulate": ["steps"], "reach": "b")").second.empty());

    STORM_SILENT_EXPECT_THROW(parse(R"("op": "Smin", "exp": "r")"), storm::exceptions::InvalidJaniException);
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
