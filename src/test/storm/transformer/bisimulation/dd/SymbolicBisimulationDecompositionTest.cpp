#include "storm-config.h"
#include "storm/environment/Environment.h"
#include "test/storm_gtest.h"

#include "storm-parsers/api/properties.h"
#include "storm-parsers/parser/FormulaParser.h"
#include "storm-parsers/parser/PrismParser.h"
#include "storm/api/bisimulation.h"
#include "storm/api/builder.h"
#include "storm/api/properties.h"
#include "storm/builder/DdPrismModelBuilder.h"
#include "storm/languages/SymbolicModelDescription.h"
#include "storm/languages/jani/Model.h"
#include "storm/modelchecker/csl/HybridMarkovAutomatonCslModelChecker.h"
#include "storm/modelchecker/prctl/SparseDtmcPrctlModelChecker.h"
#include "storm/modelchecker/prctl/SparseMdpPrctlModelChecker.h"
#include "storm/modelchecker/prctl/SymbolicDtmcPrctlModelChecker.h"
#include "storm/modelchecker/prctl/SymbolicMdpPrctlModelChecker.h"
#include "storm/modelchecker/results/CheckResult.h"
#include "storm/modelchecker/results/ExplicitQualitativeCheckResult.h"
#include "storm/modelchecker/results/ExplicitQuantitativeCheckResult.h"
#include "storm/modelchecker/results/QuantitativeCheckResult.h"
#include "storm/modelchecker/results/SymbolicQualitativeCheckResult.h"
#include "storm/models/sparse/Dtmc.h"
#include "storm/models/sparse/Mdp.h"
#include "storm/models/symbolic/Dtmc.h"
#include "storm/models/symbolic/MarkovAutomaton.h"
#include "storm/models/symbolic/Mdp.h"
#include "storm/models/symbolic/StandardRewardModel.h"
#include "storm/solver/SymbolicLinearEquationSolver.h"
#include "storm/transformer/bisimulation/dd/BisimulationDecomposition.h"
#include "storm/transformer/bisimulation/dd/BisimulationOptions.h"
#include "storm/utility/constants.h"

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
class SymbolicModelBisimulationDecomposition : public ::testing::Test {
   public:
    void SetUp() override {
        TestType::checkLibraryAvailable();
    }

    storm::Environment env;

    static const storm::dd::DdType DdType = TestType::DdType;
};

typedef ::testing::Types<Cudd, Sylvan> TestingTypes;
TYPED_TEST_SUITE(SymbolicModelBisimulationDecomposition, TestingTypes, );

TYPED_TEST(SymbolicModelBisimulationDecomposition, Die) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::prism::Program program = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/die.pm");

    std::shared_ptr<storm::models::symbolic::Model<DdType, double>> model = storm::builder::DdPrismModelBuilder<DdType, double>().build(this->env, program);
    model->getManager().execute([&]() {
        storm::dd::BisimulationDecomposition<DdType, double> decomposition(*model, storm::bisimulation::BisimulationType::Strong);
        decomposition.compute();
        std::shared_ptr<storm::models::Model<double>> quotient = decomposition.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);

        EXPECT_EQ(11ul, quotient->getNumberOfStates());
        EXPECT_EQ(17ul, quotient->getNumberOfTransitions());
        EXPECT_EQ(storm::models::ModelType::Dtmc, quotient->getType());
        EXPECT_TRUE(quotient->isSymbolicModel());

        storm::parser::FormulaParser formulaParser;
        std::shared_ptr<storm::logic::Formula const> formula = formulaParser.parseSingleFormulaFromString("P=? [F \"two\"]");

        std::vector<std::shared_ptr<storm::logic::Formula const>> formulas;
        formulas.push_back(formula);

        storm::dd::BisimulationDecomposition<DdType, double> decomposition2(*model, formulas, storm::bisimulation::BisimulationType::Strong);
        decomposition2.compute();
        quotient = decomposition2.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);

        EXPECT_EQ(5ul, quotient->getNumberOfStates());
        EXPECT_EQ(8ul, quotient->getNumberOfTransitions());
        EXPECT_EQ(storm::models::ModelType::Dtmc, quotient->getType());
        EXPECT_TRUE(quotient->isSymbolicModel());
    });
}

TYPED_TEST(SymbolicModelBisimulationDecomposition, DiePartialQuotient) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::prism::Program program = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/die.pm");

    std::shared_ptr<storm::models::symbolic::Model<DdType, double>> model = storm::builder::DdPrismModelBuilder<DdType, double>().build(this->env, program);

    model->getManager().execute([&]() {
        storm::dd::BisimulationDecomposition<DdType, double> decomposition(*model, storm::bisimulation::BisimulationType::Strong);

        std::shared_ptr<storm::models::Model<double>> quotient = decomposition.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);
        ASSERT_EQ(storm::models::ModelType::Mdp, quotient->getType());
        ASSERT_TRUE(quotient->isSymbolicModel());

        std::shared_ptr<storm::models::symbolic::Mdp<DdType, double>> quotientMdp = quotient->as<storm::models::symbolic::Mdp<DdType, double>>();

        storm::modelchecker::SymbolicMdpPrctlModelChecker<storm::models::symbolic::Mdp<DdType, double>> checker(*quotientMdp);

        storm::parser::FormulaParser formulaParser;
        std::shared_ptr<storm::logic::Formula const> minFormula = formulaParser.parseSingleFormulaFromString("Pmin=? [F \"one\"]");
        std::shared_ptr<storm::logic::Formula const> maxFormula = formulaParser.parseSingleFormulaFromString("Pmax=? [F \"one\"]");

        std::pair<double, double> resultBounds;

        std::unique_ptr<storm::modelchecker::CheckResult> result = checker.check(*minFormula);
        result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(quotientMdp->getReachableStates(), quotientMdp->getInitialStates()));
        resultBounds.first = result->asQuantitativeCheckResult<double>().sum();
        result = checker.check(*maxFormula);
        result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(quotientMdp->getReachableStates(), quotientMdp->getInitialStates()));
        resultBounds.second = result->asQuantitativeCheckResult<double>().sum();

        EXPECT_EQ(resultBounds.first, storm::utility::zero<double>());
        EXPECT_EQ(resultBounds.second, storm::utility::one<double>());

        // Perform only one step.
        decomposition.compute(1);

        quotient = decomposition.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);
        ASSERT_EQ(storm::models::ModelType::Mdp, quotient->getType());
        ASSERT_TRUE(quotient->isSymbolicModel());
        quotientMdp = quotient->as<storm::models::symbolic::Mdp<DdType, double>>();

        storm::modelchecker::SymbolicMdpPrctlModelChecker<storm::models::symbolic::Mdp<DdType, double>> checker2(*quotientMdp);

        result = checker2.check(*minFormula);
        result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(quotientMdp->getReachableStates(), quotientMdp->getInitialStates()));
        resultBounds.first = result->asQuantitativeCheckResult<double>().sum();
        result = checker2.check(*maxFormula);
        result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(quotientMdp->getReachableStates(), quotientMdp->getInitialStates()));
        resultBounds.second = result->asQuantitativeCheckResult<double>().sum();

        EXPECT_EQ(resultBounds.first, storm::utility::zero<double>());
        EXPECT_NEAR(resultBounds.second, static_cast<double>(1) / 3, 1e-6);

        // Perform only one step.
        decomposition.compute(1);

        quotient = decomposition.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);
        ASSERT_EQ(storm::models::ModelType::Mdp, quotient->getType());
        ASSERT_TRUE(quotient->isSymbolicModel());
        quotientMdp = quotient->as<storm::models::symbolic::Mdp<DdType, double>>();

        storm::modelchecker::SymbolicMdpPrctlModelChecker<storm::models::symbolic::Mdp<DdType, double>> checker3(*quotientMdp);

        result = checker3.check(*minFormula);
        result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(quotientMdp->getReachableStates(), quotientMdp->getInitialStates()));
        resultBounds.first = result->asQuantitativeCheckResult<double>().sum();
        result = checker3.check(*maxFormula);
        result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(quotientMdp->getReachableStates(), quotientMdp->getInitialStates()));
        resultBounds.second = result->asQuantitativeCheckResult<double>().sum();

        EXPECT_NEAR(resultBounds.first, static_cast<double>(1) / 6, 1e-6);
        EXPECT_NEAR(resultBounds.second, static_cast<double>(1) / 6, 1e-6);
        EXPECT_NEAR(resultBounds.first, resultBounds.second, 1e-6);

        decomposition.compute(1);

        quotient = decomposition.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);
        ASSERT_EQ(storm::models::ModelType::Dtmc, quotient->getType());
        ASSERT_TRUE(quotient->isSymbolicModel());
        std::shared_ptr<storm::models::symbolic::Dtmc<DdType, double>> quotientDtmc = quotient->as<storm::models::symbolic::Dtmc<DdType, double>>();

        storm::modelchecker::SymbolicDtmcPrctlModelChecker<storm::models::symbolic::Dtmc<DdType, double>> checker4(*quotientDtmc);

        std::shared_ptr<storm::logic::Formula const> formula = formulaParser.parseSingleFormulaFromString("P=? [F \"one\"]");

        result = checker4.check(*formula);
        result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(quotientDtmc->getReachableStates(), quotientDtmc->getInitialStates()));
        resultBounds.first = resultBounds.second = result->asQuantitativeCheckResult<double>().sum();

        EXPECT_NEAR(resultBounds.first, static_cast<double>(1) / 6, 1e-6);
    });
}

TYPED_TEST(SymbolicModelBisimulationDecomposition, Crowds) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::languages::SymbolicModelDescription smd = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/crowds5_5.pm");

    // Preprocess model to substitute all constants.
    smd = smd.preprocess();

    std::shared_ptr<storm::models::symbolic::Model<DdType, double>> model =
        storm::builder::DdPrismModelBuilder<DdType, double>().build(this->env, smd.asPrismProgram());

    model->getManager().execute([&]() {
        storm::dd::BisimulationDecomposition<DdType, double> decomposition(*model, storm::bisimulation::BisimulationType::Strong);
        decomposition.compute();
        std::shared_ptr<storm::models::Model<double>> quotient = decomposition.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);

        EXPECT_EQ(2007ul, quotient->getNumberOfStates());
        EXPECT_EQ(3738ul, quotient->getNumberOfTransitions());
        EXPECT_EQ(storm::models::ModelType::Dtmc, quotient->getType());
        EXPECT_TRUE(quotient->isSymbolicModel());

        storm::parser::FormulaParser formulaParser;
        std::shared_ptr<storm::logic::Formula const> formula = formulaParser.parseSingleFormulaFromString("P=? [F \"observe0Greater1\"]");

        std::vector<std::shared_ptr<storm::logic::Formula const>> formulas;
        formulas.push_back(formula);

        storm::dd::BisimulationDecomposition<DdType, double> decomposition2(*model, formulas, storm::bisimulation::BisimulationType::Strong);
        decomposition2.compute();
        quotient = decomposition2.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);

        EXPECT_EQ(65ul, quotient->getNumberOfStates());
        EXPECT_EQ(105ul, quotient->getNumberOfTransitions());
        EXPECT_EQ(storm::models::ModelType::Dtmc, quotient->getType());
        EXPECT_TRUE(quotient->isSymbolicModel());
    });
}

TYPED_TEST(SymbolicModelBisimulationDecomposition, TwoDice) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::prism::Program program = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/two_dice.nm");

    std::shared_ptr<storm::models::symbolic::Model<DdType, double>> model = storm::builder::DdPrismModelBuilder<DdType, double>().build(this->env, program);

    model->getManager().execute([&]() {
        storm::dd::BisimulationDecomposition<DdType, double> decomposition(*model, storm::bisimulation::BisimulationType::Strong);
        decomposition.compute();
        std::shared_ptr<storm::models::Model<double>> quotient = decomposition.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);

        EXPECT_EQ(77ul, quotient->getNumberOfStates());
        EXPECT_EQ(210ul, quotient->getNumberOfTransitions());
        EXPECT_EQ(storm::models::ModelType::Mdp, quotient->getType());
        EXPECT_TRUE(quotient->isSymbolicModel());
        EXPECT_EQ(116ul, (quotient->as<storm::models::symbolic::Mdp<DdType, double>>()->getNumberOfChoices()));

        storm::parser::FormulaParser formulaParser;
        std::shared_ptr<storm::logic::Formula const> formula = formulaParser.parseSingleFormulaFromString("Pmin=? [F \"two\"]");

        std::vector<std::shared_ptr<storm::logic::Formula const>> formulas;
        formulas.push_back(formula);

        storm::dd::BisimulationDecomposition<DdType, double> decomposition2(*model, formulas, storm::bisimulation::BisimulationType::Strong);
        decomposition2.compute();
        quotient = decomposition2.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);

        EXPECT_EQ(11ul, quotient->getNumberOfStates());
        EXPECT_EQ(34ul, quotient->getNumberOfTransitions());
        EXPECT_EQ(storm::models::ModelType::Mdp, quotient->getType());
        EXPECT_TRUE(quotient->isSymbolicModel());
        EXPECT_EQ(19ul, (quotient->as<storm::models::symbolic::Mdp<DdType, double>>()->getNumberOfChoices()));
    });
}

TYPED_TEST(SymbolicModelBisimulationDecomposition, AsynchronousLeader) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::languages::SymbolicModelDescription smd = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/leader4.nm");

    // Preprocess model to substitute all constants.
    smd = smd.preprocess();

    storm::parser::FormulaParser formulaParser;
    std::shared_ptr<storm::logic::Formula const> formula = formulaParser.parseSingleFormulaFromString("Rmax=? [F \"elected\"]");

    std::shared_ptr<storm::models::symbolic::Model<DdType, double>> model = storm::builder::DdPrismModelBuilder<DdType, double>().build(
        this->env, smd.asPrismProgram(), typename storm::builder::DdPrismModelBuilder<DdType, double>::Options(*formula));

    model->getManager().execute([&]() {
        storm::dd::BisimulationDecomposition<DdType, double> decomposition(*model, storm::bisimulation::BisimulationType::Strong);
        decomposition.compute();
        std::shared_ptr<storm::models::Model<double>> quotient = decomposition.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);

        EXPECT_EQ(252ul, quotient->getNumberOfStates());
        EXPECT_EQ(624ul, quotient->getNumberOfTransitions());
        EXPECT_EQ(storm::models::ModelType::Mdp, quotient->getType());
        EXPECT_TRUE(quotient->isSymbolicModel());
        EXPECT_EQ(500ul, (quotient->as<storm::models::symbolic::Mdp<DdType, double>>()->getNumberOfChoices()));

        std::vector<std::shared_ptr<storm::logic::Formula const>> formulas;
        formulas.push_back(formula);

        storm::dd::BisimulationDecomposition<DdType, double> decomposition2(*model, formulas, storm::bisimulation::BisimulationType::Strong);
        decomposition2.compute();
        quotient = decomposition2.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);

        EXPECT_EQ(1107ul, quotient->getNumberOfStates());
        EXPECT_EQ(2684ul, quotient->getNumberOfTransitions());
        EXPECT_EQ(storm::models::ModelType::Mdp, quotient->getType());
        EXPECT_TRUE(quotient->isSymbolicModel());
        EXPECT_EQ(2152ul, (quotient->as<storm::models::symbolic::Mdp<DdType, double>>()->getNumberOfChoices()));
    });
}

TYPED_TEST(SymbolicModelBisimulationDecomposition, SparseQuotientStateActionRewards) {
    // Regression test for the extraction of state-action rewards into a sparse quotient.
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::languages::SymbolicModelDescription smd = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/mdp/eajs.prism");

    // The reward is attached to a synchronizing action, which only the jani builder encodes in a
    // way that puts a non-zero reward on state-action pairs without a transition.
    smd = smd.toJani(true).preprocess("energy_capacity=11");
    auto properties = storm::api::parsePropertiesForSymbolicModelDescription("R{\"utilityLocal\"}max=? [F (battery_load=0)]", smd);
    ASSERT_EQ(1ul, properties.size());
    storm::jani::Model janiModel = smd.asJaniModel();
    janiModel.substituteFunctions(properties);
    smd = storm::languages::SymbolicModelDescription(janiModel);

    std::vector<std::shared_ptr<storm::logic::Formula const>> formulas = {properties.front().getRawFormula()};
    std::shared_ptr<storm::models::symbolic::Model<DdType, double>> model = storm::api::buildSymbolicModel<DdType, double>(this->env, smd, formulas);

    model->getManager().execute([&]() {
        storm::dd::BisimulationDecomposition<DdType, double> decomposition(*model, formulas, storm::bisimulation::BisimulationType::Strong);
        decomposition.compute();
        std::shared_ptr<storm::models::Model<double>> quotient = decomposition.getQuotient(storm::dd::bisimulation::QuotientFormat::Sparse);

        ASSERT_EQ(storm::models::ModelType::Mdp, quotient->getType());
        ASSERT_TRUE(quotient->isSparseModel());
        auto quotientMdp = quotient->template as<storm::models::sparse::Mdp<double>>();

        storm::modelchecker::SparseMdpPrctlModelChecker<storm::models::sparse::Mdp<double>> checker(*quotientMdp);
        std::unique_ptr<storm::modelchecker::CheckResult> result = checker.check(this->env, *formulas.front());
        result->filter(storm::modelchecker::ExplicitQualitativeCheckResult<double>(quotientMdp->getInitialStates()));

        EXPECT_NEAR(1.0 / 3.0, result->asExplicitQuantitativeCheckResult<double>().getMax(), 1e-6);
    });
}

template<storm::dd::DdType DdType>
void checkRewardsOnBisimulationQuotient(storm::Environment const& env, std::string const& path, std::string const& propertyString,
                                        std::vector<double> const& expected) {
    storm::prism::Program program = storm::parser::PrismParser::parse(path);
    auto properties = storm::api::parsePropertiesForPrismProgram(propertyString, program);
    std::vector<std::shared_ptr<storm::logic::Formula const>> formulas = storm::api::extractFormulasFromProperties(properties);

    for (auto quotientFormat : {storm::dd::bisimulation::QuotientFormat::Dd, storm::dd::bisimulation::QuotientFormat::Sparse}) {
        std::shared_ptr<storm::models::symbolic::Model<DdType, double>> model = storm::api::buildSymbolicModel<DdType, double>(env, program, formulas);
        std::shared_ptr<storm::models::Model<double>> quotient = storm::api::performBisimulationMinimization<DdType, double>(
            model, formulas, storm::bisimulation::BisimulationType::Strong, storm::dd::bisimulation::SignatureMode::Eager, quotientFormat);
        ASSERT_EQ(storm::models::ModelType::Dtmc, quotient->getType());

        model->getManager().execute([&]() {
            for (uint64_t i = 0; i < formulas.size(); ++i) {
                storm::modelchecker::CheckTask<storm::logic::Formula, double> task(*formulas[i]);
                if (quotient->isSparseModel()) {
                    auto dtmc = quotient->template as<storm::models::sparse::Dtmc<double>>();
                    storm::modelchecker::SparseDtmcPrctlModelChecker<storm::models::sparse::Dtmc<double>> checker(*dtmc);
                    std::unique_ptr<storm::modelchecker::CheckResult> result = checker.check(env, task);
                    result->filter(storm::modelchecker::ExplicitQualitativeCheckResult<double>(dtmc->getInitialStates()));
                    EXPECT_NEAR(expected[i], result->asExplicitQuantitativeCheckResult<double>().getMax(), 1e-6) << *formulas[i];
                } else {
                    auto dtmc = quotient->template as<storm::models::symbolic::Dtmc<DdType, double>>();
                    storm::modelchecker::SymbolicDtmcPrctlModelChecker<storm::models::symbolic::Dtmc<DdType, double>> checker(*dtmc);
                    std::unique_ptr<storm::modelchecker::CheckResult> result = checker.check(env, task);
                    result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(dtmc->getReachableStates(), dtmc->getInitialStates()));
                    EXPECT_NEAR(expected[i], result->asQuantitativeCheckResult<double>().getMax(), 1e-6) << *formulas[i];
                }
            }
        });
    }
}

TYPED_TEST(SymbolicModelBisimulationDecomposition, InstantaneousRewardsWithActionRewards) {
    // Instantaneous rewards only consider the state rewards, so bisimulation minimization must not add the state-action rewards to them.
    checkRewardsOnBisimulationQuotient<TestFixture::DdType>(this->env, STORM_TEST_RESOURCES_DIR "/dtmc/bisimulation_instantaneous_rewards.pm",
                                                            "R=? [I=1]; R=? [I=2]; R=? [C<=2]", {0.5, 0.0, 5.0});
}

TYPED_TEST(SymbolicModelBisimulationDecomposition, InstantaneousRewardsWithTransitionRewards) {
    // The partition refinement does not support transition rewards. They are folded into the state-action rewards, and still not counted for
    // instantaneous rewards.
    checkRewardsOnBisimulationQuotient<TestFixture::DdType>(this->env, STORM_TEST_RESOURCES_DIR "/dtmc/bisimulation_instantaneous_transition_rewards.pm",
                                                            "R=? [I=1]; R=? [I=2]; R=? [C<=2]", {0.5, 0.0, 2.5});
}

namespace {

// The exit rate of the initial state is lambda + lambda = 4, so the expected time to reach "done" is 1/4. Before
// the fix, a quotient's/converted model's exit rate incorrectly collapsed to 1, yielding 1 instead of 0.25.
template<storm::dd::DdType DdType, typename ValueType>
void checkMarkovAutomatonExitRatePreserved(storm::Environment const& env, storm::models::symbolic::MarkovAutomaton<DdType, ValueType> const& ma) {
    storm::modelchecker::HybridMarkovAutomatonCslModelChecker<storm::models::symbolic::MarkovAutomaton<DdType, ValueType>> checker(ma);
    storm::parser::FormulaParser formulaParser;
    std::shared_ptr<storm::logic::Formula const> formula = formulaParser.parseSingleFormulaFromString("Tmin=? [F \"done\"]");
    storm::modelchecker::CheckTask<storm::logic::Formula, ValueType> task(*formula);

    std::unique_ptr<storm::modelchecker::CheckResult> result = checker.check(env, task);
    result->filter(storm::modelchecker::SymbolicQualitativeCheckResult<DdType>(ma.getReachableStates(), ma.getInitialStates()));
    EXPECT_NEAR(0.25, storm::utility::convertNumber<double>(result->asQuantitativeCheckResult<ValueType>().sum()), 1e-6);
}

// Bisimulation minimization must preserve the exit rates of Markovian states, for any ValueType.
template<storm::dd::DdType DdType, typename ValueType>
void checkMarkovAutomatonExitRatesPreservedUnderBisimulation(storm::Environment const& env,
                                                             storm::languages::SymbolicModelDescription const& modelDescription) {
    std::shared_ptr<storm::models::symbolic::Model<DdType, ValueType>> model = storm::api::buildSymbolicModel<DdType, ValueType>(
        env, modelDescription, std::vector<std::shared_ptr<storm::logic::Formula const>>(), /*buildFullModel=*/true);

    model->getManager().execute([&]() {
        ASSERT_EQ(storm::models::ModelType::MarkovAutomaton, model->getType());
        EXPECT_EQ(3ul, model->getNumberOfStates());

        // Exercise both Dd-quotient extraction paths: the default one operating on new block variables (as used,
        // e.g., by the hybrid engine) and the one reusing the original row/column variables (--bisimulation:origvars).
        for (bool useOriginalVariables : {false, true}) {
            storm::dd::bisimulation::BisimulationOptions options;
            options.useOriginalVariables = useOriginalVariables;
            storm::dd::BisimulationDecomposition<DdType, ValueType> decomposition(*model, storm::bisimulation::BisimulationType::Strong, options);
            decomposition.compute();
            std::shared_ptr<storm::models::Model<ValueType>> quotient = decomposition.getQuotient(storm::dd::bisimulation::QuotientFormat::Dd);

            ASSERT_EQ(storm::models::ModelType::MarkovAutomaton, quotient->getType());
            ASSERT_TRUE(quotient->isSymbolicModel());
            // The bisimilar states 1 and 2 should have been merged into a single block.
            EXPECT_EQ(2ul, quotient->getNumberOfStates());

            checkMarkovAutomatonExitRatePreserved(env, *quotient->template as<storm::models::symbolic::MarkovAutomaton<DdType, ValueType>>());
        }
    });
}

}  // namespace

TYPED_TEST(SymbolicModelBisimulationDecomposition, MarkovAutomatonExitRates) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::prism::Program program = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/ma/bisimulation_exit_rates.ma").preprocess();

    // The Dd-based Prism model builder does not support Markov automata directly, so we go via Jani.
    storm::languages::SymbolicModelDescription modelDescription(program.toJani());

    checkMarkovAutomatonExitRatesPreservedUnderBisimulation<DdType, double>(this->env, modelDescription);

    // RationalNumber models are only supported by Sylvan, not CUDD.
    if constexpr (TestFixture::DdType == storm::dd::DdType::Sylvan) {
        checkMarkovAutomatonExitRatesPreservedUnderBisimulation<DdType, storm::RationalNumber>(this->env, modelDescription);

        // Also test exact building with conversion to double.
        std::shared_ptr<storm::models::symbolic::Model<DdType, storm::RationalNumber>> exactModel =
            storm::api::buildSymbolicModel<DdType, storm::RationalNumber>(this->env, modelDescription,
                                                                          std::vector<std::shared_ptr<storm::logic::Formula const>>(), /*buildFullModel=*/true);

        exactModel->getManager().execute([&]() {
            auto exactMa = exactModel->template as<storm::models::symbolic::MarkovAutomaton<DdType, storm::RationalNumber>>();
            ASSERT_TRUE(exactMa->hasLabel("done"));
            auto doubleMa = exactMa->template toValueType<double>();
            ASSERT_TRUE(doubleMa->hasLabel("done"));

            checkMarkovAutomatonExitRatePreserved(this->env, *doubleMa);
        });
    }
}
