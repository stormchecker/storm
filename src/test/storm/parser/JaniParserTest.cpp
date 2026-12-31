#include "storm-config.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include "test/storm_gtest.h"

#include "storm-parsers/api/model_descriptions.h"
#include "storm-parsers/parser/FormulaParser.h"
#include "storm-parsers/parser/JaniParser.h"
#include "storm/exceptions/InvalidArgumentException.h"
#include "storm/exceptions/InvalidJaniException.h"
#include "storm/exceptions/NotSupportedException.h"
#include "storm/expressions/ExpressionManager.h"
#include "storm/io/file.h"
#include "storm/languages/jani/Model.h"
#include "storm/languages/jani/ModelFeatures.h"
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

TEST(JaniParser, SkipUnsupportedPropertiesTest) {
    // Storm does not support step bounds on globally formulas. The placeholder PROPERTY is an unsupported or a malformed property.
    std::string const input = R"({
        "jani-version": 1, "name": "example", "type": "dtmc",
        "variables": [{"name": "s", "type": "int", "initial-value": 0}],
        "properties": [
            {"name": "supported", "expression": {"op": "filter", "fun": "max", "states": {"op": "initial"},
                "values": {"op": "Pmax", "exp": {"op": "F", "exp": {"op": "=", "left": "s", "right": 0}}}}},
            {"name": "other", "expression": {"op": "filter", "fun": "max", "states": {"op": "initial"},
                "values": {"op": "Pmax", "exp": PROPERTY}}}
        ],
        "automata": [{
            "name": "main", "locations": [{"name": "l"}], "initial-locations": ["l"],
            "edges": [{"location": "l", "destinations": [{"location": "l"}]}]
        }],
        "system": {"elements": [{"automaton": "main"}]}
    })";
    auto withProperty = [&input](std::string const& property) {
        std::string result = input;
        return result.replace(result.find("PROPERTY"), std::string("PROPERTY").size(), property);
    };
    auto const unsupported = withProperty(R"({"op": "G", "exp": {"op": "=", "left": "s", "right": 0}, "step-bounds": {"upper": 3}})");
    std::vector<std::string> const onlySupported{"supported"};

    // By default, the unsupported property is skipped.
    for (auto const& properties :
         {storm::api::parseJaniModelFromString(unsupported).second, storm::api::parseJaniModelFromString(unsupported, boost::none, true).second,
          storm::api::parseJaniModelFromString(unsupported, storm::jani::getAllKnownModelFeatures(), boost::none, true).second}) {
        ASSERT_EQ(1ul, properties.size());
        EXPECT_EQ("supported", properties.front().getName());
    }

    // The error names the property and the reason.
    try {
        storm::api::parseJaniModelFromString(unsupported, boost::none, false);
        FAIL() << "Expected an exception for the unsupported property.";
    } catch (storm::exceptions::NotSupportedException const& ex) {
        std::string const message = ex.what();
        EXPECT_NE(std::string::npos, message.find("\"other\"")) << message;
        EXPECT_NE(std::string::npos, message.find("Globally and step-bounds are not supported.")) << message;
        EXPECT_EQ(message.find("NotSupportedException"), message.rfind("NotSupportedException")) << message;
    }
    STORM_SILENT_EXPECT_THROW(storm::api::parseJaniModelFromString(unsupported, storm::jani::getAllKnownModelFeatures(), boost::none, false),
                              storm::exceptions::NotSupportedException);

    // The parser also raises a NotImplementedException for some properties.
    auto const notImplemented = withProperty(R"({"op": "∀", "exp": {"op": "F", "exp": {"op": "=", "left": "s", "right": 0}}})");
    EXPECT_EQ(1ul, storm::api::parseJaniModelFromString(notImplemented).second.size());
    STORM_SILENT_EXPECT_THROW(storm::api::parseJaniModelFromString(notImplemented, boost::none, false), storm::exceptions::NotSupportedException);

    // An unsupported property only raises an error if the filter selects it.
    std::vector<std::string> const onlyOther{"other"};
    ASSERT_EQ(1ul, storm::api::parseJaniModelFromString(unsupported, onlySupported, false).second.size());
    EXPECT_EQ("supported", storm::api::parseJaniModelFromString(unsupported, onlySupported, false).second.front().getName());
    STORM_SILENT_EXPECT_THROW(storm::api::parseJaniModelFromString(unsupported, onlyOther, false), storm::exceptions::NotSupportedException);
    EXPECT_TRUE(storm::api::parseJaniModelFromString(unsupported, onlyOther, true).second.empty());

    // A name in the filter that no property has is an error if nothing may be skipped.
    std::vector<std::string> const unknown{"supported", "unknown"};
    STORM_SILENT_EXPECT_THROW(storm::api::parseJaniModelFromString(unsupported, unknown, false), storm::exceptions::InvalidArgumentException);
    EXPECT_EQ(1ul, storm::api::parseJaniModelFromString(unsupported, unknown, true).second.size());

    // No property is parsed if the filter is empty.
    EXPECT_TRUE(storm::api::parseJaniModelFromString(unsupported, std::vector<std::string>(), false).second.empty());

    // A malformed property is an error in both cases, and supported properties are kept in both cases.
    auto const malformed = withProperty(R"({"op": "G"})");
    auto const supported = withProperty(R"({"op": "G", "exp": {"op": "=", "left": "s", "right": 0}})");
    for (bool skip : {true, false}) {
        STORM_SILENT_EXPECT_THROW(storm::api::parseJaniModelFromString(malformed, boost::none, skip), storm::exceptions::InvalidJaniException);
        STORM_SILENT_EXPECT_THROW(storm::api::parseJaniModelFromString(malformed, onlySupported, skip), storm::exceptions::InvalidJaniException);
        EXPECT_EQ(2ul, storm::api::parseJaniModelFromString(supported, boost::none, skip).second.size());
    }

    // Files are treated in the same way as strings.
    std::string const filename =
        (std::filesystem::temp_directory_path() / ("storm_skip_unsupported_" + std::to_string(std::random_device{}()) + ".jani")).string();
    std::ofstream(filename) << unsupported;
    EXPECT_EQ(1ul, storm::api::parseJaniModel(filename).second.size());
    EXPECT_EQ(1ul, storm::api::parseJaniModel(filename, storm::jani::getAllKnownModelFeatures()).second.size());
    EXPECT_EQ(1ul, storm::api::parseJaniModel(filename, onlySupported, false).second.size());
    STORM_SILENT_EXPECT_THROW(storm::api::parseJaniModel(filename, boost::none, false), storm::exceptions::NotSupportedException);
    STORM_SILENT_EXPECT_THROW(storm::api::parseJaniModel(filename, storm::jani::getAllKnownModelFeatures(), boost::none, false),
                              storm::exceptions::NotSupportedException);
    std::filesystem::remove(filename);
    for (bool skip : {true, false}) {
        EXPECT_EQ(12ul, storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/dtmc/die_janiproperties.jani", boost::none, skip).second.size());
    }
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
