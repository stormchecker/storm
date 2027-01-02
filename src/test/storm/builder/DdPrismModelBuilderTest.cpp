#include "storm-config.h"
#include "storm-parsers/parser/FormulaParser.h"
#include "storm/environment/Environment.h"
#include "test/storm_gtest.h"

#include "storm-parsers/parser/PrismParser.h"
#include "storm/builder/DdPrismModelBuilder.h"
#include "storm/exceptions/NotSupportedException.h"
#include "storm/exceptions/WrongFormatException.h"
#include "storm/languages/SymbolicModelDescription.h"
#include "storm/modelchecker/prctl/SymbolicMdpPrctlModelChecker.h"
#include "storm/modelchecker/results/SymbolicQualitativeCheckResult.h"
#include "storm/modelchecker/results/SymbolicQuantitativeCheckResult.h"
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

// Parses the program that consists of the given modules (with their declarations) and the given system composition.
storm::prism::Program parseComposition(std::string const& modules, std::string const& composition) {
    return storm::parser::PrismParser::parseFromString(modules + "system " + composition + " endsystem\n", "composition.nm");
}

// Retrieves the value of the given property in the initial state of the given MDP, which was built from the given program.
template<storm::dd::DdType DdType>
double checkInitialState(storm::models::symbolic::Mdp<DdType> const& mdp, storm::prism::Program const& program, std::string const& property) {
    auto const formula = storm::parser::FormulaParser(program).parseSingleFormulaFromString(property);
    storm::modelchecker::SymbolicMdpPrctlModelChecker<storm::models::symbolic::Mdp<DdType>> checker(mdp);
    auto result = checker.check(storm::Environment(), storm::modelchecker::CheckTask<storm::logic::Formula, double>(*formula, true));
    result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(mdp.getReachableStates(), mdp.getInitialStates()));
    return result->template asSymbolicQuantitativeCheckResult<DdType, double>().getMin();
}

TYPED_TEST(DdPrismModelBuilderTest, SynchronizationNondeterminismOffset) {
    // The first module has two choices for action a and synchronizes with the interleaving of the other two modules. The choice between these two has
    // to be encoded with a different nondeterminism variable than the choice of the first module, no matter on which side they are.
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    std::string modules = R"(mdp
module first
  x : [0..2] init 0;
  [a] x=0 -> (x'=1);
  [a] x=0 -> (x'=2);
endmodule
module second
  y : [0..1] init 0;
  [a] y=0 -> (y'=1);
endmodule
module third
  z : [0..1] init 0;
  [a] z=0 -> (z'=1);
endmodule
)";
    for (std::string const composition : {"first || (second ||| third)", "(second ||| third) || first"}) {
        SCOPED_TRACE(composition);
        auto const program = parseComposition(modules, composition);
        auto const model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program)->template as<storm::models::symbolic::Mdp<DdType>>();
        EXPECT_EQ(5ul, model->getNumberOfStates());
        EXPECT_EQ(8ul, model->getNumberOfTransitions());
        EXPECT_EQ(8ul, model->getNumberOfChoices());
        for (std::string const target : {"x=1 & y=1", "x=1 & z=1", "x=2 & y=1", "x=2 & z=1"}) {
            EXPECT_NEAR(1.0, checkInitialState(*model, program, "Pmax=? [F " + target + "]"), 1e-6) << target;
        }
    }

    // The first module has two choices only if the second one is not enabled, and the third module has two choices as well.
    modules = R"(mdp
module first
  x : [0..3] init 0;
  [a] x=0 -> (x'=1);
  [a] x=1 -> (x'=2);
  [a] x=1 -> (x'=3);
endmodule
module second
  y : [0..1] init 0;
  [a] x=0 & y=0 -> (y'=1);
endmodule
module third
  z : [0..2] init 0;
  [a] z=0 -> (z'=1);
  [a] z=0 -> (z'=2);
endmodule
)";
    for (std::string const composition : {"first || (second ||| third)", "(second ||| third) || first"}) {
        SCOPED_TRACE(composition);
        auto const program = parseComposition(modules, composition);
        auto const model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program)->template as<storm::models::symbolic::Mdp<DdType>>();
        EXPECT_EQ(8ul, model->getNumberOfStates());
        EXPECT_EQ(13ul, model->getNumberOfTransitions());
        EXPECT_EQ(13ul, model->getNumberOfChoices());
        EXPECT_NEAR(1.0, checkInitialState(*model, program, "Pmax=? [F x=3 & z=2]"), 1e-6);
    }

    // The second module has one choice and must pass on which nondeterminism variables the first one uses.
    modules = R"(mdp
module first
  x : [0..2] init 0;
  [a] x=0 -> (x'=1);
  [a] x=0 -> (x'=2);
endmodule
module second
  [a] true -> true;
endmodule
module third
  z : [0..2] init 0;
  [a] z=0 -> (z'=1);
  [a] z=0 -> (z'=2);
endmodule
)";
    for (std::string const composition : {"first || (second || third)", "(first || second) || third"}) {
        SCOPED_TRACE(composition);
        auto const program = parseComposition(modules, composition);
        auto const model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program)->template as<storm::models::symbolic::Mdp<DdType>>();
        EXPECT_EQ(5ul, model->getNumberOfStates());
        EXPECT_EQ(8ul, model->getNumberOfTransitions());
        EXPECT_EQ(8ul, model->getNumberOfChoices());
    }
}

TYPED_TEST(DdPrismModelBuilderTest, RenamingMergesActions) {
    // Renaming b to a merges two actions of the first module. The choice between them takes an additional nondeterminism variable.
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    std::string const modules = R"(mdp
module first
  x : [0..2] init 0;
  [a] x=0 -> (x'=1);
  [b] x=0 -> (x'=2);
endmodule
module second
  y : [0..1] init 0;
  [a] y=0 -> (y'=1);
endmodule
)";
    for (std::string const composition : {"(first || second) {b <- a}", "first {b <- a} || second"}) {
        SCOPED_TRACE(composition);
        auto const program = parseComposition(modules, composition);
        auto const model = storm::builder::DdPrismModelBuilder<DdType>().build(env, program)->template as<storm::models::symbolic::Mdp<DdType>>();
        EXPECT_EQ(3ul, model->getNumberOfStates());
        EXPECT_EQ(4ul, model->getNumberOfTransitions());
        EXPECT_EQ(4ul, model->getNumberOfChoices());
        EXPECT_NEAR(0.0, checkInitialState(*model, program, "Pmin=? [F x=1]"), 1e-6);
        EXPECT_NEAR(1.0, checkInitialState(*model, program, "Pmax=? [F x=1]"), 1e-6);
    }
}

TYPED_TEST(DdPrismModelBuilderTest, SynchronizingWritersAfterRenaming) {
    // After renaming b to a, two modules write g under action a. Hence, they must not take the action together.
    const storm::dd::DdType DdType = TestFixture::DdType;
    auto build = [](std::string const& modules, std::string const& composition) {
        return storm::builder::DdPrismModelBuilder<DdType>().build(storm::Environment(), parseComposition(modules, composition));
    };
    auto getModules = [](std::string const& type, std::string const& guard1, std::string const& guard3) {
        return type + R"(
global g : [0..2] init 0;
module first
  x : [0..1] init 0;
  [b] x=0 & )" +
               guard1 +
               R"( -> 1 : (x'=1) & (g'=2);
endmodule
module second
  y : [0..1] init 0;
  [a] y=0 -> 1 : (y'=1);
  [] y=0 -> 1 : (y'=1);
endmodule
module third
  z : [0..1] init 0;
  [a] z=0 & )" +
               guard3 +
               R"( -> 1 : (z'=1) & (g'=1);
endmodule
)";
    };
    for (std::string const type : {"dtmc", "mdp"}) {
        SCOPED_TRACE(type);
        std::string const modules = getModules(type, "true", "true");
        STORM_SILENT_EXPECT_THROW(build(modules, "(second ||| first {b <- a}) || third"), storm::exceptions::NotSupportedException);
        STORM_SILENT_EXPECT_THROW(build(modules, "third || (second ||| first {b <- a})"), storm::exceptions::NotSupportedException);
        STORM_SILENT_EXPECT_THROW(build(modules, "(second || third) || first {b <- a}"), storm::exceptions::NotSupportedException);

        // The third module is only enabled together with the first one in unreachable states.
        EXPECT_EQ(2ul, build(getModules(type, "true", "g=1"), "(second || third) || first {b <- a}")->getNumberOfStates());
        // The guards exclude that the two writing commands are taken together.
        EXPECT_EQ(2ul, build(getModules(type, "g=0", "g=1"), "(second || third) || first {b <- a}")->getNumberOfStates());
    }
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

TYPED_TEST(DdPrismModelBuilderTest, UnboundedMdp) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::languages::SymbolicModelDescription modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/unbounded.nm");
    storm::prism::Program program = modelDescription.preprocess("N=1").asPrismProgram();
    EXPECT_FALSE(storm::builder::DdPrismModelBuilder<DdType>().canHandle(program));
}
