#include "storm-config.h"
#include "storm/environment/Environment.h"
#include "test/storm_gtest.h"

#include <algorithm>
#include <fstream>
#include <sstream>

#include "storm-parsers/parser/PrismParser.h"
#include "storm/builder/DdPrismModelBuilder.h"
#include "storm/exceptions/WrongFormatException.h"
#include "storm/languages/SymbolicModelDescription.h"
#include "storm/models/symbolic/Ctmc.h"
#include "storm/models/symbolic/Dtmc.h"
#include "storm/models/symbolic/Mdp.h"
#include "storm/models/symbolic/StandardRewardModel.h"
#include "storm/settings/SettingsManager.h"
#include "storm/settings/modules/BuildSettings.h"

class Cudd {
   public:
    static void checkLibraryAvailable() {
#ifndef STORM_HAVE_CUDD
        GTEST_SKIP() << "Library CUDD not available.";
#endif
    }

    static const storm::dd::DdType DdType = storm::dd::DdType::CUDD;
};

class Sylvan {
   public:
    static void checkLibraryAvailable() {
#ifndef STORM_HAVE_SYLVAN
        GTEST_SKIP() << "Library Sylvan not available.";
#endif
    }

    static const storm::dd::DdType DdType = storm::dd::DdType::Sylvan;
};

template<typename TestType>
class DdPrismModelBuilderTest : public ::testing::Test {
   public:
    void SetUp() override {
        TestType::checkLibraryAvailable();
    }

    static const storm::dd::DdType DdType = TestType::DdType;
};

typedef ::testing::Types<Cudd, Sylvan> TestingTypes;
TYPED_TEST_SUITE(DdPrismModelBuilderTest, TestingTypes, );

TYPED_TEST(DdPrismModelBuilderTest, Dtmc) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    storm::languages::SymbolicModelDescription modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/die.pm");
    storm::prism::Program program = modelDescription.preprocess().asPrismProgram();

    std::shared_ptr<storm::models::symbolic::Model<DdType>> model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_EQ(13ul, model->getNumberOfStates());
    EXPECT_EQ(20ul, model->getNumberOfTransitions());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/brp-16-2.pm");
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_EQ(677ul, model->getNumberOfStates());
    EXPECT_EQ(867ul, model->getNumberOfTransitions());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/crowds-5-5.pm");
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_EQ(8607ul, model->getNumberOfStates());
    EXPECT_EQ(15113ul, model->getNumberOfTransitions());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/leader-3-5.pm");
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_EQ(273ul, model->getNumberOfStates());
    EXPECT_EQ(397ul, model->getNumberOfTransitions());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/nand-5-2.pm");
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_EQ(1728ul, model->getNumberOfStates());
    EXPECT_EQ(2505ul, model->getNumberOfTransitions());
}

TYPED_TEST(DdPrismModelBuilderTest, Ctmc) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    storm::languages::SymbolicModelDescription modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/ctmc/cluster2.sm", true);
    storm::prism::Program program = modelDescription.preprocess().asPrismProgram();

    std::shared_ptr<storm::models::symbolic::Model<DdType>> model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_EQ(276ul, model->getNumberOfStates());
    EXPECT_EQ(1120ul, model->getNumberOfTransitions());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/ctmc/embedded2.sm", true);
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_EQ(3478ul, model->getNumberOfStates());
    EXPECT_EQ(14639ul, model->getNumberOfTransitions());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/ctmc/polling2.sm", true);
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_EQ(12ul, model->getNumberOfStates());
    EXPECT_EQ(22ul, model->getNumberOfTransitions());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/ctmc/fms2.sm", true);
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_EQ(810ul, model->getNumberOfStates());
    EXPECT_EQ(3699ul, model->getNumberOfTransitions());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/ctmc/tandem5.sm", true);
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_EQ(66ul, model->getNumberOfStates());
    EXPECT_EQ(189ul, model->getNumberOfTransitions());
}

TYPED_TEST(DdPrismModelBuilderTest, Mdp) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    storm::languages::SymbolicModelDescription modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/two_dice.nm");
    storm::prism::Program program = modelDescription.preprocess().asPrismProgram();
    std::shared_ptr<storm::models::symbolic::Model<DdType>> model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);

    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    std::shared_ptr<storm::models::symbolic::Mdp<DdType>> mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(169ul, mdp->getNumberOfStates());
    EXPECT_EQ(436ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(254ul, mdp->getNumberOfChoices());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/leader3.nm");
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(364ul, mdp->getNumberOfStates());
    EXPECT_EQ(654ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(573ul, mdp->getNumberOfChoices());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/coin2-2.nm");
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(272ul, mdp->getNumberOfStates());
    EXPECT_EQ(492ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(400ul, mdp->getNumberOfChoices());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/csma2-2.nm");
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(1038ul, mdp->getNumberOfStates());
    EXPECT_EQ(1282ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(1054ul, mdp->getNumberOfChoices());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/firewire3-0.5.nm");
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(4093ul, mdp->getNumberOfStates());
    EXPECT_EQ(5585ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(5519ul, mdp->getNumberOfChoices());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/wlan0-2-2.nm");
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(37ul, mdp->getNumberOfStates());
    EXPECT_EQ(59ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(59ul, mdp->getNumberOfChoices());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/sync.nm");
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(5ul, mdp->getNumberOfStates());
    EXPECT_EQ(24ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(12ul, mdp->getNumberOfChoices());
}

TYPED_TEST(DdPrismModelBuilderTest, Composition) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;

    storm::languages::SymbolicModelDescription modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/system_composition.nm");
    storm::prism::Program program = modelDescription.preprocess().asPrismProgram();

    std::shared_ptr<storm::models::symbolic::Model<DdType>> model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);

    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    std::shared_ptr<storm::models::symbolic::Mdp<DdType>> mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(21ul, mdp->getNumberOfStates());
    EXPECT_EQ(61ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(61ul, mdp->getNumberOfChoices());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/system_composition2.nm");
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(8ul, mdp->getNumberOfStates());
    EXPECT_EQ(21ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(21ul, mdp->getNumberOfChoices());
}

TYPED_TEST(DdPrismModelBuilderTest, GlobalVariablesInInterleaving) {
    // Two actions are interleaved, of which only one writes the global variable. The builder used to drop these writes if they occur in the second action,
    // and to leave the variable unconstrained after the second action if they occur in the first.
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    storm::languages::SymbolicModelDescription modelDescription =
        storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/global_variable_labeled_action.pm");
    storm::prism::Program program = modelDescription.preprocess().asPrismProgram();
    std::shared_ptr<storm::models::symbolic::Model<DdType>> model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_EQ(6ul, model->getNumberOfStates());
    EXPECT_EQ(9ul, model->getNumberOfTransitions());

    modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/global_variable_interleaving.nm");
    program = modelDescription.preprocess().asPrismProgram();
    model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
    EXPECT_EQ(6ul, model->getNumberOfStates());
    EXPECT_EQ(9ul, model->getNumberOfTransitions());
    ASSERT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    EXPECT_EQ(7ul, model->template as<storm::models::symbolic::Mdp<DdType>>()->getNumberOfChoices());
}

TYPED_TEST(DdPrismModelBuilderTest, GlobalVariablesInInterleavingOfThreeModules) {
    // The result of interleaving two modules is interleaved with a third one. One module writes g, one writes h, and one writes no global variable. They
    // take every position in the composition, which does not change the model.
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    std::ifstream file(STORM_TEST_RESOURCES_DIR "/mdp/global_variable_interleaving_three_modules.nm");
    std::stringstream input;
    input << file.rdbuf();
    std::string const modules = input.str().substr(0, input.str().find("system"));

    std::vector<std::string> names = {"first", "second", "third"};
    do {
        for (bool const nestedLeft : {true, false}) {
            std::string const composition =
                nestedLeft ? "(" + names[0] + " ||| " + names[1] + ") ||| " + names[2] : names[0] + " ||| (" + names[1] + " ||| " + names[2] + ")";
            SCOPED_TRACE(composition);
            storm::prism::Program const program =
                storm::parser::PrismParser::parseFromString(modules + "system " + composition + " endsystem\n", "three_modules.nm");
            auto const model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program);
            EXPECT_EQ(18ul, model->getNumberOfStates());
            EXPECT_EQ(37ul, model->getNumberOfTransitions());
            ASSERT_TRUE(model->getType() == storm::models::ModelType::Mdp);
            EXPECT_EQ(25ul, model->template as<storm::models::symbolic::Mdp<DdType>>()->getNumberOfChoices());
        }
    } while (std::next_permutation(names.begin(), names.end()));
}

TYPED_TEST(DdPrismModelBuilderTest, UnboundedMdp) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::languages::SymbolicModelDescription modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/unbounded.nm");
    storm::prism::Program program = modelDescription.preprocess("N=1").asPrismProgram();
    EXPECT_FALSE(storm::builder::DdPrismModelBuilder<DdType>().canHandle(program));
}
