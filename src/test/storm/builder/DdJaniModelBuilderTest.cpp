#include "storm-config.h"
#include "storm/environment/Environment.h"
#include "test/storm_gtest.h"

#include "storm-parsers/api/model_descriptions.h"
#include "storm-parsers/parser/JaniParser.h"
#include "storm-parsers/parser/PrismParser.h"
#include "storm/api/builder.h"
#include "storm/api/properties.h"
#include "storm/api/transformation.h"
#include "storm/api/verification.h"
#include "storm/builder/DdJaniModelBuilder.h"
#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/exceptions/NotSupportedException.h"
#include "storm/exceptions/WrongFormatException.h"
#include "storm/languages/SymbolicModelDescription.h"
#include "storm/languages/jani/Compositions.h"
#include "storm/modelchecker/results/ExplicitQualitativeCheckResult.h"
#include "storm/modelchecker/results/QuantitativeCheckResult.h"
#include "storm/modelchecker/results/SymbolicQualitativeCheckResult.h"
#include "storm/models/sparse/Mdp.h"
#include "storm/models/symbolic/Ctmc.h"
#include "storm/models/symbolic/Dtmc.h"
#include "storm/models/symbolic/Mdp.h"
#include "storm/models/symbolic/StandardRewardModel.h"
#include "storm/transformer/SymbolicToSparseTransformer.h"

namespace {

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
class DdJaniModelBuilderTest : public ::testing::Test {
   public:
    void SetUp() override {
        TestType::checkLibraryAvailable();
    }

    storm::jani::Model getJaniModelFromPrism(std::string const& pathInTestResourcesDir, bool prismCompatability = false) {
        storm::languages::SymbolicModelDescription modelDescription =
            storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/" + pathInTestResourcesDir, prismCompatability);
        auto m = modelDescription.toJani(true).preprocess().asJaniModel();
        auto unsupportedFeatures = m.restrictToFeatures(storm::builder::DdJaniModelBuilder<DdType, double>::getSupportedJaniFeatures());
        EXPECT_TRUE(unsupportedFeatures.empty()) << "Model '" << pathInTestResourcesDir << "' uses unsupported feature(s) " << unsupportedFeatures.toString();
        return m;
    }

    static const storm::dd::DdType DdType = TestType::DdType;
};

typedef ::testing::Types<Cudd, Sylvan> TestingTypes;
TYPED_TEST_SUITE(DdJaniModelBuilderTest, TestingTypes, );

TYPED_TEST(DdJaniModelBuilderTest, Dtmc) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    auto janiModel = this->getJaniModelFromPrism("/dtmc/die.pm");

    storm::builder::DdJaniModelBuilder<DdType, double> builder;
    std::shared_ptr<storm::models::symbolic::Model<DdType>> model = builder.build(env, janiModel);
    EXPECT_EQ(13ul, model->getNumberOfStates());
    EXPECT_EQ(20ul, model->getNumberOfTransitions());

    janiModel = this->getJaniModelFromPrism("/dtmc/brp-16-2.pm");
    model = builder.build(env, janiModel);
    EXPECT_EQ(677ul, model->getNumberOfStates());
    EXPECT_EQ(867ul, model->getNumberOfTransitions());

    janiModel = this->getJaniModelFromPrism("/dtmc/crowds-5-5.pm");
    model = builder.build(env, janiModel);
    EXPECT_EQ(8607ul, model->getNumberOfStates());
    EXPECT_EQ(15113ul, model->getNumberOfTransitions());

    janiModel = this->getJaniModelFromPrism("/dtmc/leader-3-5.pm");
    model = builder.build(env, janiModel);
    EXPECT_EQ(273ul, model->getNumberOfStates());
    EXPECT_EQ(397ul, model->getNumberOfTransitions());

    janiModel = this->getJaniModelFromPrism("/dtmc/nand-5-2.pm");
    model = builder.build(env, janiModel);
    EXPECT_EQ(1728ul, model->getNumberOfStates());
    EXPECT_EQ(2505ul, model->getNumberOfTransitions());
}

TYPED_TEST(DdJaniModelBuilderTest, Ctmc) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    auto janiModel = this->getJaniModelFromPrism("/ctmc/cluster2.sm", true);
    storm::builder::DdJaniModelBuilder<DdType, double> builder;
    std::shared_ptr<storm::models::symbolic::Model<DdType>> model = builder.build(env, janiModel);
    EXPECT_EQ(276ul, model->getNumberOfStates());
    EXPECT_EQ(1120ul, model->getNumberOfTransitions());

    janiModel = this->getJaniModelFromPrism("/ctmc/embedded2.sm", true);
    model = builder.build(env, janiModel);
    EXPECT_EQ(3478ul, model->getNumberOfStates());
    EXPECT_EQ(14639ul, model->getNumberOfTransitions());

    janiModel = this->getJaniModelFromPrism("/ctmc/polling2.sm", true);
    model = builder.build(env, janiModel);
    EXPECT_EQ(12ul, model->getNumberOfStates());
    EXPECT_EQ(22ul, model->getNumberOfTransitions());

    janiModel = this->getJaniModelFromPrism("/ctmc/fms2.sm", true);
    model = builder.build(env, janiModel);
    EXPECT_EQ(810ul, model->getNumberOfStates());
    EXPECT_EQ(3699ul, model->getNumberOfTransitions());

    janiModel = this->getJaniModelFromPrism("/ctmc/tandem5.sm", true);
    model = builder.build(env, janiModel);
    EXPECT_EQ(66ul, model->getNumberOfStates());
    EXPECT_EQ(189ul, model->getNumberOfTransitions());
}

TYPED_TEST(DdJaniModelBuilderTest, Mdp) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    auto janiModel = this->getJaniModelFromPrism("/mdp/two_dice.nm");
    storm::builder::DdJaniModelBuilder<DdType, double> builder;
    std::shared_ptr<storm::models::symbolic::Model<DdType>> model = builder.build(env, janiModel);

    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    std::shared_ptr<storm::models::symbolic::Mdp<DdType>> mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(169ul, mdp->getNumberOfStates());
    EXPECT_EQ(436ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(254ul, mdp->getNumberOfChoices());

    janiModel = this->getJaniModelFromPrism("/mdp/leader3.nm");
    model = builder.build(env, janiModel);

    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(364ul, mdp->getNumberOfStates());
    EXPECT_EQ(654ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(573ul, mdp->getNumberOfChoices());

    janiModel = this->getJaniModelFromPrism("/mdp/coin2-2.nm");
    model = builder.build(env, janiModel);

    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(272ul, mdp->getNumberOfStates());
    EXPECT_EQ(492ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(400ul, mdp->getNumberOfChoices());

    janiModel = this->getJaniModelFromPrism("/mdp/csma2-2.nm");
    model = builder.build(env, janiModel);

    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(1038ul, mdp->getNumberOfStates());
    EXPECT_EQ(1282ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(1054ul, mdp->getNumberOfChoices());

    janiModel = this->getJaniModelFromPrism("/mdp/firewire3-0.5.nm");
    model = builder.build(env, janiModel);

    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(4093ul, mdp->getNumberOfStates());
    EXPECT_EQ(5585ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(5519ul, mdp->getNumberOfChoices());

    janiModel = this->getJaniModelFromPrism("/mdp/wlan0-2-2.nm");
    model = builder.build(env, janiModel);

    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(37ul, mdp->getNumberOfStates());
    EXPECT_EQ(59ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(59ul, mdp->getNumberOfChoices());

    janiModel = this->getJaniModelFromPrism("/mdp/sync.nm");
    model = builder.build(env, janiModel);

    EXPECT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    EXPECT_EQ(5ul, mdp->getNumberOfStates());
    EXPECT_EQ(24ul, mdp->getNumberOfTransitions());
    EXPECT_EQ(12ul, mdp->getNumberOfChoices());
}

TYPED_TEST(DdJaniModelBuilderTest, StateActionRewardsOfSynchronizingActions) {
    // Regression test: the reward of the synchronizing action 'tick' is assigned by an automaton that has no nondeterminism of its own, so the reward
    // must not be nonzero for nondeterminism encodings of the other automata that are not choices of the model.
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    storm::languages::SymbolicModelDescription modelDescription = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/eajs.prism");
    storm::jani::Model janiModel = modelDescription.toJani(true).preprocess("energy_capacity=11").asJaniModel();
    janiModel.substituteFunctions();

    storm::builder::DdJaniModelBuilder<DdType, double> builder;
    std::shared_ptr<storm::models::symbolic::Model<DdType>> model =
        builder.build(env, janiModel, typename storm::builder::DdJaniModelBuilder<DdType, double>::Options(false, true));
    ASSERT_TRUE(model->getType() == storm::models::ModelType::Mdp);
    std::shared_ptr<storm::models::symbolic::Mdp<DdType>> mdp = model->template as<storm::models::symbolic::Mdp<DdType>>();

    ASSERT_TRUE(mdp->hasRewardModel("utilityLocal"));
    ASSERT_TRUE(mdp->getRewardModel("utilityLocal").hasStateActionRewards());
    storm::dd::Bdd<DdType> choices = mdp->getQualitativeTransitionMatrix().existsAbstract(mdp->getColumnVariables());
    storm::dd::Bdd<DdType> rewardChoices = mdp->getRewardModel("utilityLocal").getStateActionRewardVector().notZero();
    EXPECT_FALSE(rewardChoices.isZero());
    EXPECT_TRUE((rewardChoices && !choices).isZero());

    // The translation to a sparse model must not introduce choices without transitions.
    std::shared_ptr<storm::models::sparse::Mdp<double>> sparseMdp = storm::transformer::SymbolicMdpToSparseMdpTransformer<DdType, double>::translate(*mdp);
    EXPECT_EQ(mdp->getNumberOfStates(), sparseMdp->getNumberOfStates());
    EXPECT_EQ(mdp->getNumberOfChoices(), sparseMdp->getNumberOfChoices());
    uint64_t rowsWithoutTransitions = 0;
    for (uint64_t row = 0; row < sparseMdp->getTransitionMatrix().getRowCount(); ++row) {
        if (sparseMdp->getTransitionMatrix().getRowEntryCount(row) == 0) {
            ++rowsWithoutTransitions;
        }
    }
    EXPECT_EQ(0ul, rowsWithoutTransitions);
}

TYPED_TEST(DdJaniModelBuilderTest, SynchronizationVectors) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    auto janiModel = this->getJaniModelFromPrism("/mdp/SmallPrismTest.nm");

    storm::builder::DdJaniModelBuilder<DdType, double> builder;

    // Start by checking the original composition.
    std::shared_ptr<storm::models::symbolic::Model<DdType>> model = builder.build(env, janiModel);
    EXPECT_EQ(7ul, model->getNumberOfStates());
    EXPECT_EQ(10ul, model->getNumberOfTransitions());

    // Now we tweak it's system composition to check whether synchronization vectors work.
    std::vector<std::shared_ptr<storm::jani::Composition>> automataCompositions;
    automataCompositions.push_back(std::make_shared<storm::jani::AutomatonComposition>("one"));
    automataCompositions.push_back(std::make_shared<storm::jani::AutomatonComposition>("two"));
    automataCompositions.push_back(std::make_shared<storm::jani::AutomatonComposition>("three"));

    // First, make all actions non-synchronizing.
    std::vector<storm::jani::SynchronizationVector> synchronizationVectors;

    std::vector<std::string> inputVector;
    inputVector.push_back("a");
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    synchronizationVectors.emplace_back(inputVector);
    inputVector.clear();
    inputVector.push_back("c");
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    synchronizationVectors.emplace_back(inputVector);
    inputVector.clear();
    inputVector.push_back("d");
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    synchronizationVectors.emplace_back(inputVector);
    inputVector.clear();
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back("b");
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    synchronizationVectors.emplace_back(inputVector);
    inputVector.clear();
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back("c");
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    synchronizationVectors.emplace_back(inputVector);
    inputVector.clear();
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back("c");
    synchronizationVectors.emplace_back(inputVector);
    inputVector.clear();

    std::shared_ptr<storm::jani::Composition> newComposition = std::make_shared<storm::jani::ParallelComposition>(automataCompositions, synchronizationVectors);
    janiModel.setSystemComposition(newComposition);
    model = builder.build(env, janiModel);
    EXPECT_EQ(24ul, model->getNumberOfStates());
    EXPECT_EQ(48ul, model->getNumberOfTransitions());

    // Then, make only a, b and c synchronize.
    synchronizationVectors.clear();
    inputVector.clear();
    inputVector.push_back("a");
    inputVector.push_back("b");
    inputVector.push_back("c");
    synchronizationVectors.emplace_back(inputVector, "d");
    inputVector.clear();
    inputVector.push_back("c");
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    synchronizationVectors.emplace_back(inputVector);
    inputVector.clear();
    inputVector.push_back("d");
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    synchronizationVectors.emplace_back(inputVector);
    inputVector.clear();
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back("c");
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    synchronizationVectors.emplace_back(inputVector);

    newComposition = std::make_shared<storm::jani::ParallelComposition>(automataCompositions, synchronizationVectors);
    janiModel.setSystemComposition(newComposition);
    model = builder.build(env, janiModel);
    EXPECT_EQ(7ul, model->getNumberOfStates());
    EXPECT_EQ(10ul, model->getNumberOfTransitions());

    synchronizationVectors.clear();
    inputVector.clear();
    inputVector.push_back("a");
    inputVector.push_back("b");
    inputVector.push_back("c");
    synchronizationVectors.emplace_back(inputVector, "d");
    inputVector.clear();
    inputVector.push_back("c");
    inputVector.push_back("c");
    inputVector.push_back("a");
    synchronizationVectors.emplace_back(inputVector, "d");
    inputVector.clear();
    inputVector.push_back("d");
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    synchronizationVectors.emplace_back(inputVector);
    newComposition = std::make_shared<storm::jani::ParallelComposition>(automataCompositions, synchronizationVectors);
    janiModel.setSystemComposition(newComposition);
    model = builder.build(env, janiModel);
    EXPECT_EQ(3ul, model->getNumberOfStates());
    EXPECT_EQ(3ul, model->getNumberOfTransitions());

    synchronizationVectors.clear();
    inputVector.clear();
    inputVector.push_back("a");
    inputVector.push_back("b");
    inputVector.push_back("c");
    synchronizationVectors.emplace_back(inputVector, "d");
    inputVector.clear();
    inputVector.push_back("c");
    inputVector.push_back("c");
    inputVector.push_back("a");
    synchronizationVectors.emplace_back(inputVector, "d");
    inputVector.clear();
    inputVector.push_back("d");
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    synchronizationVectors.emplace_back(inputVector);
    inputVector.clear();
    inputVector.push_back("d");
    inputVector.push_back("c");
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    synchronizationVectors.emplace_back(inputVector, "b");
    newComposition = std::make_shared<storm::jani::ParallelComposition>(automataCompositions, synchronizationVectors);
    janiModel.setSystemComposition(newComposition);
    model = builder.build(env, janiModel);
    EXPECT_EQ(4ul, model->getNumberOfStates());
    EXPECT_EQ(5ul, model->getNumberOfTransitions());
}

TYPED_TEST(DdJaniModelBuilderTest, Composition) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    auto janiModel = this->getJaniModelFromPrism("/mdp/system_composition.nm");

    storm::builder::DdJaniModelBuilder<DdType, double> builder;
    STORM_SILENT_EXPECT_THROW(std::shared_ptr<storm::models::symbolic::Model<DdType>> model = builder.build(env, janiModel),
                              storm::exceptions::WrongFormatException);

    janiModel = this->getJaniModelFromPrism("/mdp/system_composition2.nm");
    STORM_SILENT_EXPECT_THROW(std::shared_ptr<storm::models::symbolic::Model<DdType>> model = builder.build(env, janiModel),
                              storm::exceptions::WrongFormatException);
}

TYPED_TEST(DdJaniModelBuilderTest, SynchronizingWritersOfGlobalVariable) {
    // Two synchronizing automata both have edges that write the global variable g, but these are enabled in different states.
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    auto modelAndProperties = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/mdp/synchronizing_writers.jani");
    auto formulas = storm::api::extractFormulasFromProperties(modelAndProperties.second);
    ASSERT_EQ(1ul, formulas.size());
    auto task = storm::api::createTask<double>(formulas.front(), true);

    storm::builder::DdJaniModelBuilder<DdType, double> builder;
    auto model = builder.build(env, modelAndProperties.first);
    EXPECT_EQ(3ul, model->getNumberOfStates());
    EXPECT_EQ(5ul, model->getNumberOfTransitions());
    EXPECT_EQ(4ul, model->getNumberOfChoices());
    auto result = storm::api::verifyWithDdEngine<DdType, double>(env, model, task);
    ASSERT_NE(nullptr, result);
    result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(model->getReachableStates(), model->getInitialStates()));

    auto sparseModel = storm::api::buildSparseModel<double>(modelAndProperties.first, storm::builder::BuilderOptions(formulas));
    auto sparseResult = storm::api::verifyWithSparseEngine<double>(env, sparseModel, task);
    ASSERT_NE(nullptr, sparseResult);
    sparseResult->filter(storm::modelchecker::ExplicitQualitativeCheckResult<double>(sparseModel->getInitialStates()));
    double sparseValue = sparseResult->template asQuantitativeCheckResult<double>().getMax();
    EXPECT_NEAR(0.5, sparseValue, 1e-6);
    EXPECT_NEAR(sparseValue, result->template asQuantitativeCheckResult<double>().getMax(), 1e-6);

    // Here, both automata write g in a state that is only reachable because one of them wrote g before.
    auto janiModel = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/mdp/synchronizing_writers_same_state.jani").first;
    STORM_SILENT_EXPECT_THROW(builder.build(env, janiModel), storm::exceptions::WrongFormatException);
}

TYPED_TEST(DdJaniModelBuilderTest, SynchronizingWritersOfGlobalVariableOtherModelTypes) {
    // As above, but for the other model types. For DTMCs and CTMCs, the transitions of several edges or synchronization vectors may in addition be added up:
    // - same_result: a synchronization vector with two alternating writers has the same result as another vector that writes g in the same state.
    // - overlapping_edges: two edges of an automaton are enabled in a state, and only one of them writes g.
    // - no_conflict: as before, and the automata both write g in a state that is only reachable if g changes when the other one of these edges is taken.
    const storm::dd::DdType DdType = TestFixture::DdType;
    struct ExpectedModel {
        std::string file;
        uint64_t states;
        uint64_t transitions;
        double value;
    };
    std::vector<ExpectedModel> const expectedModels = {
        {"dtmc/synchronizing_writers.jani", 3, 4, 0.5},
        {"ctmc/synchronizing_writers.jani", 3, 4, 0.5},
        {"ma/synchronizing_writers.jani", 4, 6, 0.5},
        {"dtmc/synchronizing_writers_same_result.jani", 4, 5, 0.5},
        {"ctmc/synchronizing_writers_same_result.jani", 4, 5, 0.5},
        {"dtmc/synchronizing_writers_overlapping_edges.jani", 2, 2, 0.0},
        {"ctmc/synchronizing_writers_overlapping_edges.jani", 2, 2, 0.0},
        {"dtmc/synchronizing_writers_no_conflict.jani", 2, 2, 0.0},
        {"ctmc/synchronizing_writers_no_conflict.jani", 2, 2, 0.0},
    };
    for (auto const& expected : expectedModels) {
        SCOPED_TRACE(expected.file);
        storm::Environment env;
        auto modelAndProperties = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/" + expected.file);
        auto formulas = storm::api::extractFormulasFromProperties(modelAndProperties.second);
        ASSERT_EQ(1ul, formulas.size());
        std::shared_ptr<storm::models::symbolic::Model<DdType>> model;
        EXPECT_NO_THROW(model = (storm::api::buildSymbolicModel<DdType, double>(env, modelAndProperties.first, formulas)));
        if (!model) {
            continue;
        }
        EXPECT_EQ(expected.states, model->getNumberOfStates());
        EXPECT_EQ(expected.transitions, model->getNumberOfTransitions());
        if (model->getNumberOfStates() != expected.states || model->getNumberOfTransitions() != expected.transitions) {
            // A wrong model may have rows that are not stochastic, which the translation does not support.
            continue;
        }

        auto translatedModel = storm::api::transformSymbolicToSparseModel<DdType, double>(model, formulas);
        auto sparseModel = storm::api::buildSparseModel<double>(modelAndProperties.first, storm::builder::BuilderOptions(formulas));
        for (auto const& modelToCheck : {translatedModel, sparseModel}) {
            auto result = storm::api::verifyWithSparseEngine<double>(env, modelToCheck, storm::api::createTask<double>(formulas.front(), true));
            ASSERT_NE(nullptr, result);
            result->filter(storm::modelchecker::ExplicitQualitativeCheckResult<double>(modelToCheck->getInitialStates()));
            EXPECT_NEAR(expected.value, result->template asQuantitativeCheckResult<double>().getMax(), 1e-6);
        }
    }
}

TYPED_TEST(DdJaniModelBuilderTest, SynchronizingRewardPartiallyWrittenGlobalVariable) {
    // The first automaton has a reward on its synchronizing edge. The second one writes the global variable g only in another state than the one in which
    // the reward is obtained. There, g must not contribute to the exit rate of the second automaton, which is used to weigh the reward.
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    auto modelAndProperties = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/ctmc/synchronizing_reward_global_variable.jani");
    auto formulas = storm::api::extractFormulasFromProperties(modelAndProperties.second);
    ASSERT_EQ(1ul, formulas.size());
    auto model = storm::api::buildSymbolicModel<DdType, double>(env, modelAndProperties.first, formulas);
    EXPECT_EQ(3ul, model->getNumberOfStates());
    EXPECT_EQ(3ul, model->getNumberOfTransitions());
    auto result = storm::api::verifyWithHybridEngine<DdType, double>(env, model, storm::api::createTask<double>(formulas.front(), true));
    ASSERT_NE(nullptr, result);
    result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(model->getReachableStates(), model->getInitialStates()));
    EXPECT_NEAR(1.0, result->template asQuantitativeCheckResult<double>().getMax(), 1e-6);
}

TYPED_TEST(DdJaniModelBuilderTest, InputEnabling) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    auto janiModel = this->getJaniModelFromPrism("/mdp/SmallPrismTest2.nm");

    storm::builder::DdJaniModelBuilder<DdType, double> builder;

    // Make some automaton compositions input-enabled.
    std::vector<std::shared_ptr<storm::jani::Composition>> automataCompositions;
    automataCompositions.push_back(std::make_shared<storm::jani::AutomatonComposition>("one"));
    automataCompositions.push_back(std::make_shared<storm::jani::AutomatonComposition>("two"));
    automataCompositions.push_back(std::make_shared<storm::jani::AutomatonComposition>("three", std::set<std::string>{"a"}));

    // Create the synchronization vectors.
    std::vector<storm::jani::SynchronizationVector> synchronizationVectors;
    std::vector<std::string> inputVector;
    inputVector.push_back("a");
    inputVector.push_back("b");
    inputVector.push_back("c");
    synchronizationVectors.emplace_back(inputVector, "d");
    inputVector.clear();
    inputVector.push_back("c");
    inputVector.push_back("c");
    inputVector.push_back("a");
    synchronizationVectors.emplace_back(inputVector, "d");
    inputVector.clear();
    inputVector.push_back("d");
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    inputVector.push_back(storm::jani::SynchronizationVector::NO_ACTION_INPUT);
    synchronizationVectors.emplace_back(inputVector);

    std::shared_ptr<storm::jani::Composition> newComposition = std::make_shared<storm::jani::ParallelComposition>(automataCompositions, synchronizationVectors);
    janiModel.setSystemComposition(newComposition);
    std::shared_ptr<storm::models::symbolic::Model<DdType>> model = builder.build(env, janiModel);
    EXPECT_EQ(4ul, model->getNumberOfStates());
    EXPECT_EQ(5ul, model->getNumberOfTransitions());
}

TYPED_TEST(DdJaniModelBuilderTest, SynchronizationNondeterminismOffset) {
    // A and C both have two edges labeled with the synchronizing action, B (between them) has one. The local
    // nondeterminism variables of C must not overlap with those of A, otherwise A's choice to set x and C's
    // unguarded edge can no longer be combined and the state with x=1 is unreachable.
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    auto janiModel = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/mdp/sync_nondeterminism_offset.jani").first;
    storm::builder::DdJaniModelBuilder<DdType, double> builder;
    auto model = builder.build(env, janiModel);
    EXPECT_EQ(3ul, model->getNumberOfStates());
    EXPECT_EQ(8ul, model->getNumberOfTransitions());
    EXPECT_EQ(8ul, model->getNumberOfChoices());
}

TYPED_TEST(DdJaniModelBuilderTest, SharedFunctionChain) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    auto input = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/mdp/shared_function_chain.jani");
    input.first.substituteFunctions(input.second);
    auto formulas = storm::api::extractFormulasFromProperties(input.second);
    storm::Environment env;
    auto model = storm::api::buildSymbolicModel<DdType, double>(env, input.first, formulas);
    EXPECT_EQ(2ul, model->getNumberOfStates());
    EXPECT_EQ(2ul, model->getNumberOfTransitions());
    EXPECT_EQ(2ul, model->getNumberOfChoices());
    // The two states toggle: x=1 is certain after one step and impossible at step zero.
    std::vector<double> expected{1.0, 1.0, 0.0};
    ASSERT_EQ(expected.size(), formulas.size());
    for (uint64_t i = 0; i < formulas.size(); ++i) {
        auto result = storm::api::verifyWithDdEngine<DdType, double>(env, model, storm::api::createTask<double>(formulas[i], true));
        ASSERT_NE(nullptr, result);
        result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(model->getReachableStates(), model->getInitialStates()));
        EXPECT_EQ(expected[i], result->template asQuantitativeCheckResult<double>().getMax());
    }
}

TYPED_TEST(DdJaniModelBuilderTest, LocalTransientVariable) {
    // A transient variable that is local to an automaton and only assigned in some destinations.
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    auto janiModel = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/mdp/local_transient_variable.jani").first;
    storm::builder::DdJaniModelBuilder<DdType, double> builder;
    auto model = builder.build(env, janiModel);
    EXPECT_EQ(3ul, model->getNumberOfStates());
    EXPECT_EQ(8ul, model->getNumberOfChoices());
}

TYPED_TEST(DdJaniModelBuilderTest, OverlappingEdgesGlobalVariable) {
    // Three edges are enabled in the initial state, and only one of them writes the global variable g. Two edges have the same action; the third one has
    // another action whose synchronization vector has the same result. If an edge that does not write g gets no identity for it, g can change.
    const storm::dd::DdType DdType = TestFixture::DdType;
    for (std::string const file : {"dtmc/overlapping_edges_global_variable.jani", "ctmc/overlapping_edges_global_variable.jani"}) {
        auto modelAndProperties = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/" + file);
        auto formulas = storm::api::extractFormulasFromProperties(modelAndProperties.second);
        ASSERT_EQ(1ul, formulas.size()) << file;
        storm::Environment env;
        auto model = storm::api::buildSymbolicModel<DdType, double>(env, modelAndProperties.first, formulas);
        EXPECT_EQ(3ul, model->getNumberOfStates()) << file;
        EXPECT_EQ(4ul, model->getNumberOfTransitions()) << file;
        auto result = storm::api::verifyWithHybridEngine<DdType, double>(env, model, storm::api::createTask<double>(formulas.front(), true));
        ASSERT_NE(nullptr, result) << file;
        result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(model->getReachableStates(), model->getInitialStates()));
        EXPECT_NEAR(1.0 / 3.0, result->template asQuantitativeCheckResult<double>().getMax(), 1e-6) << file;
    }
}

TYPED_TEST(DdJaniModelBuilderTest, AssignmentLevels) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    std::map<std::string, std::map<std::string, double>> expected = {{"levels_det_transient", {{"xb=2", 1.0}}},
                                                                     {"levels_random_transient", {{"agree1", 0.5}, {"mismatch", 0.0}, {"agree2", 0.5}}},
                                                                     {"levels_next_state_read", {{"agree1", 0.5}, {"mismatch", 0.0}}},
                                                                     {"levels_receiver_flips", {{"a1b2", 0.125}, {"a2b3", 0.375}, {"a1b3", 0.0}}},
                                                                     {"levels_three_levels", {{"xc=3", 1.0}}},
                                                                     {"levels_edge_assignment", {{"agree1", 0.5}, {"mismatch", 0.0}}},
                                                                     {"levels_bool_transient", {{"agree1", 0.5}, {"mismatch", 0.0}}}};
    for (auto const& [file, expectedValues] : expected) {
        auto modelAndProperties = storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/mdp/" + file + ".jani");
        auto formulas = storm::api::extractFormulasFromProperties(modelAndProperties.second);
        EXPECT_TRUE((storm::builder::DdJaniModelBuilder<DdType, double>::canHandle(modelAndProperties.first))) << file;
        storm::Environment env;
        typename storm::builder::DdJaniModelBuilder<DdType, double>::Options allRewardModels(true, true);
        std::shared_ptr<storm::models::symbolic::Model<DdType, double>> model;
        ASSERT_NO_THROW(model = (storm::builder::DdJaniModelBuilder<DdType, double>().build(env, modelAndProperties.first, allRewardModels))) << file;
        ASSERT_EQ(expectedValues.size(), formulas.size()) << file;
        for (uint64_t i = 0; i < formulas.size(); ++i) {
            auto result = storm::api::verifyWithDdEngine<DdType, double>(env, model, storm::api::createTask<double>(formulas[i], true));
            result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(model->getReachableStates(), model->getInitialStates()));
            EXPECT_NEAR(expectedValues.at(modelAndProperties.second[i].getName()), result->template asQuantitativeCheckResult<double>().getMax(), 1e-6)
                << file << " " << modelAndProperties.second[i].getName();
        }
    }
}

TYPED_TEST(DdJaniModelBuilderTest, AssignmentLevelsUnsupported) {
    // Models that use assignment levels in ways the symbolic builder does not support. The explicit builder handles
    // them (see ExplicitJaniModelBuilderTest).
    const storm::dd::DdType DdType = TestFixture::DdType;
    auto parse = [](std::string const& file) { return storm::api::parseJaniModel(STORM_TEST_RESOURCES_DIR "/mdp/" + file + ".jani"); };
    auto build = [](std::pair<storm::jani::Model, std::vector<storm::jani::Property>> const& modelAndProperties) {
        storm::Environment env;
        typename storm::builder::DdJaniModelBuilder<DdType, double>::Options options(storm::api::extractFormulasFromProperties(modelAndProperties.second));
        return storm::builder::DdJaniModelBuilder<DdType, double>().build(env, modelAndProperties.first, options);
    };

    // A variable that is written at two different levels.
    auto janiModel = parse("levels_write_two_levels");
    EXPECT_FALSE((storm::builder::DdJaniModelBuilder<DdType, double>::canHandle(janiModel.first)));
    STORM_SILENT_EXPECT_THROW(build(janiModel), storm::exceptions::NotSupportedException);

    // Two synchronizing automata write the same passed transient variable.
    STORM_SILENT_EXPECT_THROW(build(parse("levels_two_writers")), storm::exceptions::WrongFormatException);

    // A reward variable whose value depends on a value passed within the step.
    STORM_SILENT_EXPECT_THROW(build(parse("levels_reward_depends_on_passed")), storm::exceptions::NotSupportedException);

    // A reward model that refers to a passed transient variable.
    janiModel = parse("levels_reward_is_passed");
    EXPECT_FALSE((storm::builder::DdJaniModelBuilder<DdType, double>::canHandle(janiModel.first, janiModel.second)));
    // Without properties, all reward models are built, and passed transient variables are skipped.
    EXPECT_TRUE((storm::builder::DdJaniModelBuilder<DdType, double>::canHandle(janiModel.first)));
    STORM_SILENT_EXPECT_THROW(build(janiModel), storm::exceptions::NotSupportedException);

    // An edge assignment to a reward variable at a level above the lowest one.
    STORM_SILENT_EXPECT_THROW(build(parse("levels_edge_reward_level")), storm::exceptions::NotSupportedException);

    // A location's transient value that depends on a passed transient variable.
    janiModel = parse("levels_location_reads_passed");
    EXPECT_FALSE((storm::builder::DdJaniModelBuilder<DdType, double>::canHandle(janiModel.first)));
    STORM_SILENT_EXPECT_THROW(build(janiModel), storm::exceptions::NotSupportedException);
}

}  // namespace
