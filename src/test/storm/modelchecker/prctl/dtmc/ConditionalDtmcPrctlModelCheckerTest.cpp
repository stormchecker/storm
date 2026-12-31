#include "storm-config.h"

#include <optional>
#include "test/storm_gtest.h"

#include "storm-parsers/parser/FormulaParser.h"
#include "storm-parsers/parser/PrismParser.h"
#include "storm/api/builder.h"
#include "storm/environment/solver/EigenSolverEnvironment.h"
#include "storm/environment/solver/GmmxxSolverEnvironment.h"
#include "storm/environment/solver/NativeSolverEnvironment.h"
#include "storm/exceptions/InvalidPropertyException.h"
#include "storm/expressions/ExpressionManager.h"
#include "storm/logic/Formulas.h"
#include "storm/modelchecker/prctl/SparseDtmcPrctlModelChecker.h"
#include "storm/modelchecker/results/ExplicitQuantitativeCheckResult.h"
#include "storm/models/sparse/StandardRewardModel.h"
#include "storm/storage/SparseMatrix.h"

namespace {

#ifdef STORM_HAVE_GMM
class GmmxxDoubleGmresEnvironment {
   public:
    typedef double ValueType;
    static const bool isExact = false;
    static storm::Environment createEnvironment() {
        storm::Environment env;
        env.solver().setLinearEquationSolverType(storm::solver::EquationSolverType::Gmmxx);
        env.solver().gmmxx().setMethod(storm::solver::GmmxxLinearEquationSolverMethod::Gmres);
        env.solver().gmmxx().setPreconditioner(storm::solver::GmmxxLinearEquationSolverPreconditioner::Ilu);
        env.solver().gmmxx().setPrecision(storm::utility::convertNumber<storm::RationalNumber>(1e-8));
        return env;
    }
};

class EigenDoubleDGmresEnvironment {
   public:
    typedef double ValueType;
    static const bool isExact = false;
    static storm::Environment createEnvironment() {
        storm::Environment env;
        env.solver().setLinearEquationSolverType(storm::solver::EquationSolverType::Eigen);
        env.solver().eigen().setMethod(storm::solver::EigenLinearEquationSolverMethod::DGmres);
        env.solver().eigen().setPreconditioner(storm::solver::EigenLinearEquationSolverPreconditioner::Ilu);
        env.solver().eigen().setPrecision(storm::utility::convertNumber<storm::RationalNumber>(1e-8));
        return env;
    }
};
#endif

class EigenRationalLUEnvironment {
   public:
    typedef storm::RationalNumber ValueType;
    static const bool isExact = true;
    static storm::Environment createEnvironment() {
        storm::Environment env;
        env.solver().setLinearEquationSolverType(storm::solver::EquationSolverType::Eigen);
        env.solver().eigen().setMethod(storm::solver::EigenLinearEquationSolverMethod::SparseLU);
        return env;
    }
};

class NativeSorEnvironment {
   public:
    typedef double ValueType;
    static const bool isExact = false;
    static storm::Environment createEnvironment() {
        storm::Environment env;
        env.solver().setLinearEquationSolverType(storm::solver::EquationSolverType::Native);
        env.solver().native().setMethod(storm::solver::NativeLinearEquationSolverMethod::SOR);
        env.solver().native().setSorOmega(storm::utility::convertNumber<storm::RationalNumber>(0.9));
        env.solver().native().setPrecision(storm::utility::convertNumber<storm::RationalNumber>(1e-8));
        return env;
    }
};

class NativePowerEnvironment {
   public:
    typedef double ValueType;
    static const bool isExact = false;
    static storm::Environment createEnvironment() {
        storm::Environment env;
        env.solver().setLinearEquationSolverType(storm::solver::EquationSolverType::Native);
        env.solver().native().setMethod(storm::solver::NativeLinearEquationSolverMethod::Power);
        env.solver().native().setPrecision(storm::utility::convertNumber<storm::RationalNumber>(1e-8));
        return env;
    }
};

class NativeWalkerChaeEnvironment {
   public:
    typedef double ValueType;
    static const bool isExact = false;
    static storm::Environment createEnvironment() {
        storm::Environment env;
        env.solver().setLinearEquationSolverType(storm::solver::EquationSolverType::Native);
        env.solver().native().setMethod(storm::solver::NativeLinearEquationSolverMethod::WalkerChae);
        env.solver().native().setPrecision(storm::utility::convertNumber<storm::RationalNumber>(1e-8));
        env.solver().native().setMaximalNumberOfIterations(50000);
        return env;
    }
};

template<typename TestType>
class ConditionalDtmcPrctlModelCheckerTest : public ::testing::Test {
   public:
    typedef typename TestType::ValueType ValueType;
    ConditionalDtmcPrctlModelCheckerTest() : _environment(TestType::createEnvironment()) {}

    void SetUp() override {
#ifndef STORM_HAVE_SMT_SOLVER
        GTEST_SKIP() << "No SMT solver available.";
#endif
    }

    storm::Environment const& env() const {
        return _environment;
    }
    ValueType parseNumber(std::string const& input) const {
        return storm::utility::convertNumber<ValueType>(input);
    }
    ValueType precision() const {
        return TestType::isExact ? parseNumber("0") : parseNumber("1e-6");
    }

   private:
    storm::Environment _environment;
};

typedef ::testing::Types<
#ifdef STORM_HAVE_GMM
    GmmxxDoubleGmresEnvironment, EigenDoubleDGmresEnvironment,
#endif
    EigenRationalLUEnvironment, NativeSorEnvironment, NativePowerEnvironment, NativeWalkerChaeEnvironment>
    TestingTypes;

TYPED_TEST_SUITE(ConditionalDtmcPrctlModelCheckerTest, TestingTypes, );

TYPED_TEST(ConditionalDtmcPrctlModelCheckerTest, BranchDependentTransitionRewards) {
    using ValueType = typename TestFixture::ValueType;
    using Dtmc = storm::models::sparse::Dtmc<ValueType>;
    using RewardModel = storm::models::sparse::StandardRewardModel<ValueType>;

    // Both branches reach the goal, but only the transition to the left earns a reward.
    storm::storage::SparseMatrixBuilder<ValueType> transitions(4, 4), rewards(4, 4);
    transitions.addNextValue(0, 1, this->parseNumber("1/2"));
    transitions.addNextValue(0, 2, this->parseNumber("1/2"));
    transitions.addNextValue(1, 3, ValueType(1));
    transitions.addNextValue(2, 3, ValueType(1));
    transitions.addNextValue(3, 3, ValueType(1));
    rewards.addNextValue(0, 1, ValueType(10));

    storm::models::sparse::StateLabeling labels(4);
    uint64_t state = 0;
    for (auto name : {"init", "left", "right", "goal"}) {
        labels.addLabel(name);
        labels.addLabelToState(name, state++);
    }
    RewardModel rewardModel(std::nullopt, std::nullopt, rewards.build());
    Dtmc dtmc(transitions.build(), labels, {{"", rewardModel}});
    storm::modelchecker::SparseDtmcPrctlModelChecker<Dtmc> checker(dtmc);
    storm::parser::FormulaParser parser(std::make_shared<storm::expressions::ExpressionManager>());
    auto check = [&](std::string const& property) {
        auto formula = parser.parseSingleFormulaFromString(property);
        return checker.check(this->env(), *formula)->template asExplicitQuantitativeCheckResult<ValueType>()[0];
    };
    EXPECT_NEAR(this->parseNumber("5"), check("R=? [F \"goal\"]"), this->precision());
    EXPECT_NEAR(this->parseNumber("10"), check("R=? [F \"goal\" || F \"left\"]"), this->precision());
    EXPECT_NEAR(this->parseNumber("0"), check("R=? [F \"goal\" || F \"right\"]"), this->precision());
}

TYPED_TEST(ConditionalDtmcPrctlModelCheckerTest, ReweightedTransitionRewards) {
    using ValueType = typename TestFixture::ValueType;
    using Dtmc = storm::models::sparse::Dtmc<ValueType>;
    using RewardModel = storm::models::sparse::StandardRewardModel<ValueType>;

    // State 1 always reaches the condition (3), whereas state 2 does so with probability 1/2.
    // Conditioning changes the initial split from (1/2, 1/2) to (2/3, 1/3).
    storm::storage::SparseMatrixBuilder<ValueType> transitions(5, 5), rewards(5, 5);
    auto half = this->parseNumber("1/2");
    transitions.addNextValue(0, 1, half);
    transitions.addNextValue(0, 2, half);
    transitions.addNextValue(1, 3, ValueType(1));
    transitions.addNextValue(2, 3, half);
    transitions.addNextValue(2, 4, half);
    transitions.addNextValue(3, 4, ValueType(1));
    transitions.addNextValue(4, 4, ValueType(1));
    rewards.addNextValue(0, 1, ValueType(9));
    rewards.addNextValue(0, 2, ValueType(3));
    rewards.addNextValue(2, 3, ValueType(6));
    rewards.addNextValue(2, 4, ValueType(100));
    rewards.addNextValue(3, 4, ValueType(7));

    storm::models::sparse::StateLabeling labels(5);
    labels.addLabel("init");
    labels.addLabelToState("init", 0);
    labels.addLabel("condition");
    labels.addLabelToState("condition", 3);
    labels.addLabel("goal");
    labels.addLabelToState("goal", 4);
    RewardModel rewardModel(std::vector<ValueType>{1, 0, 0, 0, 0}, std::vector<ValueType>{2, 0, 0, 0, 0}, rewards.build());
    Dtmc dtmc(transitions.build(), labels, {{"", rewardModel}});
    storm::modelchecker::SparseDtmcPrctlModelChecker<Dtmc> checker(dtmc);
    storm::parser::FormulaParser parser(std::make_shared<storm::expressions::ExpressionManager>());
    auto formula = parser.parseSingleFormulaFromString("R=? [F \"goal\" || F \"condition\"]");
    auto result = checker.check(this->env(), *formula);
    // Initial state and action rewards, conditioned branch rewards, and the reward after reaching the condition:
    // 1 + 2 + (2/3 * 9 + 1/3 * 3) + 1/3 * 6 + 7 = 19.
    EXPECT_NEAR(this->parseNumber("19"), result->template asExplicitQuantitativeCheckResult<ValueType>()[0], this->precision());
}

TYPED_TEST(ConditionalDtmcPrctlModelCheckerTest, Conditional) {
    typedef typename TestFixture::ValueType ValueType;

    storm::prism::Program program = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/test_conditional.pm");

    storm::generator::NextStateGeneratorOptions options;
    options.setBuildAllLabels().setBuildAllRewardModels();
    std::shared_ptr<storm::models::sparse::Model<ValueType>> model = storm::builder::ExplicitModelBuilder<ValueType>(program, options).build();
    ASSERT_TRUE(model->getType() == storm::models::ModelType::Dtmc);
    ASSERT_EQ(4ul, model->getNumberOfStates());
    ASSERT_EQ(5ul, model->getNumberOfTransitions());

    std::shared_ptr<storm::models::sparse::Dtmc<ValueType>> dtmc = model->template as<storm::models::sparse::Dtmc<ValueType>>();

    storm::modelchecker::SparseDtmcPrctlModelChecker<storm::models::sparse::Dtmc<ValueType>> checker(*dtmc);

    // A parser that we use for conveniently constructing the formulas.

    auto expManager = std::make_shared<storm::expressions::ExpressionManager>();
    storm::parser::FormulaParser formulaParser(expManager);
    std::shared_ptr<storm::logic::Formula const> formula = formulaParser.parseSingleFormulaFromString("P=? [F \"target\"]");

    std::unique_ptr<storm::modelchecker::CheckResult> result = checker.check(this->env(), *formula);
    storm::modelchecker::ExplicitQuantitativeCheckResult<ValueType>& quantitativeResult1 = result->asExplicitQuantitativeCheckResult<ValueType>();
    EXPECT_NEAR(this->parseNumber("0.5"), quantitativeResult1[0], this->precision());

    formula = formulaParser.parseSingleFormulaFromString("P=? [F \"target\" || F \"condition\"]");

    result = checker.check(this->env(), *formula);
    storm::modelchecker::ExplicitQuantitativeCheckResult<ValueType>& quantitativeResult2 = result->asExplicitQuantitativeCheckResult<ValueType>();
    EXPECT_NEAR(storm::utility::one<ValueType>(), quantitativeResult2[0], this->precision());

    formula = formulaParser.parseSingleFormulaFromString("P=? [F \"target\" || F \"unreachable\"]");

    STORM_SILENT_EXPECT_THROW(checker.check(this->env(), *formula), storm::exceptions::InvalidPropertyException);

    formula = formulaParser.parseSingleFormulaFromString("R=? [F \"target\"]");

    result = checker.check(this->env(), *formula);
    storm::modelchecker::ExplicitQuantitativeCheckResult<ValueType>& quantitativeResult3 = result->asExplicitQuantitativeCheckResult<ValueType>();
    EXPECT_EQ(storm::utility::positiveInfinity<ValueType>(), quantitativeResult3[0]);

    formula = formulaParser.parseSingleFormulaFromString("R=? [F \"target\" || F \"condition\"]");

    result = checker.check(this->env(), *formula);
    storm::modelchecker::ExplicitQuantitativeCheckResult<ValueType>& quantitativeResult4 = result->asExplicitQuantitativeCheckResult<ValueType>();
    EXPECT_NEAR(storm::utility::one<ValueType>(), quantitativeResult4[0], this->precision());

    formula = formulaParser.parseSingleFormulaFromString("R=? [F \"target\" || F \"unreachable\"]");

    STORM_SILENT_EXPECT_THROW(checker.check(this->env(), *formula), storm::exceptions::InvalidPropertyException);
}

TYPED_TEST(ConditionalDtmcPrctlModelCheckerTest, ConditionalUnreachableFromInitialState) {
    typedef typename TestFixture::ValueType ValueType;

    // In this model, the condition is reachable from one of the two initial states only.
    storm::prism::Program program = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/test_conditional_multiple_initial.pm");

    storm::generator::NextStateGeneratorOptions options;
    options.setBuildAllLabels().setBuildAllRewardModels();
    std::shared_ptr<storm::models::sparse::Model<ValueType>> model = storm::builder::ExplicitModelBuilder<ValueType>(program, options).build();
    ASSERT_TRUE(model->getType() == storm::models::ModelType::Dtmc);
    ASSERT_EQ(4ul, model->getNumberOfStates());

    std::shared_ptr<storm::models::sparse::Dtmc<ValueType>> dtmc = model->template as<storm::models::sparse::Dtmc<ValueType>>();
    ASSERT_EQ(2ul, dtmc->getInitialStates().getNumberOfSetBits());
    storm::storage::BitVector initialStatesWithoutCondition = dtmc->getInitialStates() & ~dtmc->getStates("start");
    ASSERT_EQ(1ul, initialStatesWithoutCondition.getNumberOfSetBits());

    storm::modelchecker::SparseDtmcPrctlModelChecker<storm::models::sparse::Dtmc<ValueType>> checker(*dtmc);

    auto expManager = std::make_shared<storm::expressions::ExpressionManager>();
    storm::parser::FormulaParser formulaParser(expManager);

    std::shared_ptr<storm::logic::Formula const> formula = formulaParser.parseSingleFormulaFromString("P=? [F \"target\" || F \"condition\"]");

    // If we are only interested in the initial states, the value is undefined for the initial state that cannot reach the condition.
    STORM_SILENT_EXPECT_THROW(checker.check(this->env(), storm::modelchecker::CheckTask<storm::logic::Formula, ValueType>(*formula, true)),
                              storm::exceptions::InvalidPropertyException);

    // If all states are relevant, the undefined values are reported as infinity.
    std::unique_ptr<storm::modelchecker::CheckResult> result = checker.check(this->env(), *formula);
    storm::modelchecker::ExplicitQuantitativeCheckResult<ValueType>& quantitativeResult1 = result->asExplicitQuantitativeCheckResult<ValueType>();
    EXPECT_NEAR(storm::utility::one<ValueType>(), quantitativeResult1[*dtmc->getStates("start").begin()], this->precision());
    EXPECT_EQ(storm::utility::positiveInfinity<ValueType>(), quantitativeResult1[*initialStatesWithoutCondition.begin()]);

    formula = formulaParser.parseSingleFormulaFromString("R=? [F \"target\" || F \"condition\"]");

    STORM_SILENT_EXPECT_THROW(checker.check(this->env(), storm::modelchecker::CheckTask<storm::logic::Formula, ValueType>(*formula, true)),
                              storm::exceptions::InvalidPropertyException);

    result = checker.check(this->env(), *formula);
    storm::modelchecker::ExplicitQuantitativeCheckResult<ValueType>& quantitativeResult2 = result->asExplicitQuantitativeCheckResult<ValueType>();
    EXPECT_NEAR(storm::utility::one<ValueType>(), quantitativeResult2[*dtmc->getStates("start").begin()], this->precision());
    EXPECT_EQ(storm::utility::positiveInfinity<ValueType>(), quantitativeResult2[*initialStatesWithoutCondition.begin()]);
}

TYPED_TEST(ConditionalDtmcPrctlModelCheckerTest, ConditionStateIsLastState) {
    // Test case taken from https://github.com/stormchecker/storm/issues/1227
    typedef typename TestFixture::ValueType ValueType;

    storm::prism::Program program = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/test_conditional_baier_transformation.pm");

    storm::generator::NextStateGeneratorOptions options;
    options.setBuildAllLabels();
    std::shared_ptr<storm::models::sparse::Model<ValueType>> model = storm::builder::ExplicitModelBuilder<ValueType>(program, options).build();
    ASSERT_TRUE(model->getType() == storm::models::ModelType::Dtmc);
    std::shared_ptr<storm::models::sparse::Dtmc<ValueType>> dtmc = model->template as<storm::models::sparse::Dtmc<ValueType>>();
    ASSERT_EQ(3ul, dtmc->getNumberOfStates());
    // The condition state is the last state, so its copy for the paths that have reached the condition is the last row of the Baier transformation. No
    // transition enters that copy, so its column is only there if the transformed matrix is square.
    ASSERT_EQ(2ul, *dtmc->getStates("condition").begin());

    storm::modelchecker::SparseDtmcPrctlModelChecker<storm::models::sparse::Dtmc<ValueType>> checker(*dtmc);
    auto expManager = std::make_shared<storm::expressions::ExpressionManager>();
    storm::parser::FormulaParser formulaParser(expManager);
    std::shared_ptr<storm::logic::Formula const> formula = formulaParser.parseSingleFormulaFromString("P=? [F \"goal\" || F \"condition\"]");

    std::unique_ptr<storm::modelchecker::CheckResult> result = checker.check(this->env(), *formula);
    storm::modelchecker::ExplicitQuantitativeCheckResult<ValueType>& quantitativeResult = result->asExplicitQuantitativeCheckResult<ValueType>();
    EXPECT_NEAR(storm::utility::one<ValueType>(), quantitativeResult[*dtmc->getInitialStates().begin()], this->precision());
}

TYPED_TEST(ConditionalDtmcPrctlModelCheckerTest, ConditionStateCannotReachTarget) {
    typedef typename TestFixture::ValueType ValueType;

    storm::prism::Program program = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/test_conditional_baier_transformation.pm");

    storm::generator::NextStateGeneratorOptions options;
    options.setBuildAllLabels();
    std::shared_ptr<storm::models::sparse::Model<ValueType>> model = storm::builder::ExplicitModelBuilder<ValueType>(program, options).build();
    ASSERT_TRUE(model->getType() == storm::models::ModelType::Dtmc);
    std::shared_ptr<storm::models::sparse::Dtmc<ValueType>> dtmc = model->template as<storm::models::sparse::Dtmc<ValueType>>();
    ASSERT_EQ(3ul, dtmc->getNumberOfStates());

    storm::modelchecker::SparseDtmcPrctlModelChecker<storm::models::sparse::Dtmc<ValueType>> checker(*dtmc);
    auto expManager = std::make_shared<storm::expressions::ExpressionManager>();
    storm::parser::FormulaParser formulaParser(expManager);
    // With target and condition swapped, the condition state s=5 cannot reach the target s=4, so the Baier transformation moves it to its deadlock state.
    std::shared_ptr<storm::logic::Formula const> formula = formulaParser.parseSingleFormulaFromString("P=? [F \"condition\" || F \"goal\"]");

    std::unique_ptr<storm::modelchecker::CheckResult> result = checker.check(this->env(), *formula);
    storm::modelchecker::ExplicitQuantitativeCheckResult<ValueType>& quantitativeResult = result->asExplicitQuantitativeCheckResult<ValueType>();
    EXPECT_NEAR(this->parseNumber("1/2"), quantitativeResult[*dtmc->getInitialStates().begin()], this->precision());
}

TYPED_TEST(ConditionalDtmcPrctlModelCheckerTest, RewardAccumulation) {
    typedef typename TestFixture::ValueType ValueType;

    storm::prism::Program program = storm::parser::PrismParser::parse(STORM_TEST_RESOURCES_DIR "/dtmc/test_conditional.pm");

    storm::generator::NextStateGeneratorOptions options;
    options.setBuildAllLabels().setBuildAllRewardModels();
    std::shared_ptr<storm::models::sparse::Model<ValueType>> model = storm::builder::ExplicitModelBuilder<ValueType>(program, options).build();
    std::shared_ptr<storm::models::sparse::Dtmc<ValueType>> dtmc = model->template as<storm::models::sparse::Dtmc<ValueType>>();
    storm::modelchecker::SparseDtmcPrctlModelChecker<storm::models::sparse::Dtmc<ValueType>> checker(*dtmc);

    // PRISM syntax does not support reward accumulations.
    auto checkConditionalReward = [&](storm::logic::RewardAccumulation const& accumulation) {
        auto target = std::make_shared<storm::logic::EventuallyFormula>(std::make_shared<storm::logic::AtomicLabelFormula>("target"),
                                                                        storm::logic::FormulaContext::Reward, accumulation);
        auto condition = std::make_shared<storm::logic::EventuallyFormula>(std::make_shared<storm::logic::AtomicLabelFormula>("condition"));
        storm::logic::RewardOperatorFormula formula(
            std::make_shared<storm::logic::ConditionalFormula>(target, condition, storm::logic::FormulaContext::Reward));
        return checker.check(this->env(), formula)->template asExplicitQuantitativeCheckResult<ValueType>()[*dtmc->getInitialStates().begin()];
    };

    // The model only has state rewards, i.e., rewards that are collected upon exiting a state.
    storm::logic::RewardAccumulation const steps(true, false, false), exit(false, false, true);
    EXPECT_NEAR(storm::utility::one<ValueType>(), checkConditionalReward(exit), this->precision());
    EXPECT_NEAR(storm::utility::zero<ValueType>(), checkConditionalReward(steps), this->precision());
}
}  // namespace
