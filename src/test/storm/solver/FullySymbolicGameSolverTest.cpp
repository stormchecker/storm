#include "storm-config.h"
#include "test/storm_gtest.h"

#include "storm/adapters/RationalNumberAdapter.h"
#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"
#include "storm/environment/Environment.h"
#include "storm/settings/SettingsManager.h"
#include "storm/settings/modules/NativeEquationSolverSettings.h"
#include "storm/solver/SymbolicGameSolver.h"
#include "storm/utility/solver.h"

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
class FullySymbolicGameSolverTest : public ::testing::Test {
   public:
    void SetUp() override {
        TestType::checkLibraryAvailable();
    }

    static const storm::dd::DdType DdType = TestType::DdType;
};

typedef ::testing::Types<Cudd, Sylvan> TestingTypes;
TYPED_TEST_SUITE(FullySymbolicGameSolverTest, TestingTypes, );

TYPED_TEST(FullySymbolicGameSolverTest, Solve) {
    const storm::dd::DdType DdType = TestFixture::DdType;
    storm::Environment env;
    // Create some variables.
    auto manager(storm::dd::DdManager<DdType>::createWithDefaultEnvironment());
    std::pair<storm::expressions::Variable, storm::expressions::Variable> state = manager->addMetaVariable("x", 1, 4);
    std::pair<storm::expressions::Variable, storm::expressions::Variable> pl1 = manager->addMetaVariable("a", 0, 1);
    std::pair<storm::expressions::Variable, storm::expressions::Variable> pl2 = manager->addMetaVariable("b", 0, 1);

    storm::dd::Bdd<DdType> allRows = manager->getBddZero();
    std::set<storm::expressions::Variable> rowMetaVariables({state.first});
    std::set<storm::expressions::Variable> columnMetaVariables({state.second});
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> rowColumnMetaVariablePairs = {state};
    std::set<storm::expressions::Variable> player1Variables({pl1.first});
    std::set<storm::expressions::Variable> player2Variables({pl2.first});

    // Construct simple game.
    storm::dd::Add<DdType, double> matrix =
        manager->getEncoding(state.first, 1).template toAdd<double>() * manager->getEncoding(state.second, 2).template toAdd<double>() *
        manager->getEncoding(pl1.first, 0).template toAdd<double>() * manager->getEncoding(pl2.first, 0).template toAdd<double>() * manager->getConstant(0.6);
    matrix += manager->getEncoding(state.first, 1).template toAdd<double>() * manager->getEncoding(state.second, 1).template toAdd<double>() *
              manager->getEncoding(pl1.first, 0).template toAdd<double>() * manager->getEncoding(pl2.first, 0).template toAdd<double>() *
              manager->getConstant(0.4);

    matrix += manager->getEncoding(state.first, 1).template toAdd<double>() * manager->getEncoding(state.second, 2).template toAdd<double>() *
              manager->getEncoding(pl1.first, 0).template toAdd<double>() * manager->getEncoding(pl2.first, 1).template toAdd<double>() *
              manager->getConstant(0.2);
    matrix += manager->getEncoding(state.first, 1).template toAdd<double>() * manager->getEncoding(state.second, 3).template toAdd<double>() *
              manager->getEncoding(pl1.first, 0).template toAdd<double>() * manager->getEncoding(pl2.first, 1).template toAdd<double>() *
              manager->getConstant(0.8);

    matrix += manager->getEncoding(state.first, 1).template toAdd<double>() * manager->getEncoding(state.second, 3).template toAdd<double>() *
              manager->getEncoding(pl1.first, 1).template toAdd<double>() * manager->getEncoding(pl2.first, 0).template toAdd<double>() *
              manager->getConstant(0.5);
    matrix += manager->getEncoding(state.first, 1).template toAdd<double>() * manager->getEncoding(state.second, 4).template toAdd<double>() *
              manager->getEncoding(pl1.first, 1).template toAdd<double>() * manager->getEncoding(pl2.first, 0).template toAdd<double>() *
              manager->getConstant(0.5);

    matrix += manager->getEncoding(state.first, 1).template toAdd<double>() * manager->getEncoding(state.second, 1).template toAdd<double>() *
              manager->getEncoding(pl1.first, 1).template toAdd<double>() * manager->getEncoding(pl2.first, 1).template toAdd<double>() *
              manager->template getConstant<double>(1);

    std::unique_ptr<storm::solver::SymbolicGameSolverFactory<DdType, double>> solverFactory(new storm::solver::SymbolicGameSolverFactory<DdType, double>());

    storm::dd::Bdd<DdType> tmp = matrix.toBdd().existsAbstract({state.second});
    storm::dd::Bdd<DdType> illegalPlayer2Mask = !tmp && manager->getRange(state.first);
    storm::dd::Bdd<DdType> illegalPlayer1Mask = tmp.existsAbstract({pl2.first});
    illegalPlayer2Mask &= illegalPlayer1Mask;
    illegalPlayer1Mask &= !illegalPlayer1Mask && manager->getRange(state.first);

    std::unique_ptr<storm::solver::SymbolicGameSolver<DdType>> solver =
        solverFactory->create(matrix, allRows, illegalPlayer1Mask, illegalPlayer2Mask, rowMetaVariables, columnMetaVariables, rowColumnMetaVariablePairs,
                              player1Variables, player2Variables);

    // Create solution and target state vector.
    storm::dd::Add<DdType, double> x = manager->template getAddZero<double>();
    storm::dd::Add<DdType, double> b =
        manager->getEncoding(state.first, 2).template toAdd<double>() + manager->getEncoding(state.first, 4).template toAdd<double>();

    // Now solve the game with different strategies for the players.
    storm::dd::Add<DdType> result = solver->solveGame(env, storm::OptimizationDirection::Minimize, storm::OptimizationDirection::Minimize, x, b);
    result *= manager->getEncoding(state.first, 1).template toAdd<double>();
    result = result.sumAbstract({state.first});
    EXPECT_NEAR(0, result.getValue(), storm::settings::getModule<storm::settings::modules::NativeEquationSolverSettings>().getPrecision());

    x = manager->template getAddZero<double>();
    result = solver->solveGame(env, storm::OptimizationDirection::Minimize, storm::OptimizationDirection::Maximize, x, b);
    result *= manager->getEncoding(state.first, 1).template toAdd<double>();
    result = result.sumAbstract({state.first});
    EXPECT_NEAR(0.5, result.getValue(), storm::settings::getModule<storm::settings::modules::NativeEquationSolverSettings>().getPrecision());

    x = manager->template getAddZero<double>();
    result = solver->solveGame(env, storm::OptimizationDirection::Maximize, storm::OptimizationDirection::Minimize, x, b);
    result *= manager->getEncoding(state.first, 1).template toAdd<double>();
    result = result.sumAbstract({state.first});
    EXPECT_NEAR(0.2, result.getValue(), storm::settings::getModule<storm::settings::modules::NativeEquationSolverSettings>().getPrecision());

    x = manager->template getAddZero<double>();
    result = solver->solveGame(env, storm::OptimizationDirection::Maximize, storm::OptimizationDirection::Maximize, x, b);
    result *= manager->getEncoding(state.first, 1).template toAdd<double>();
    result = result.sumAbstract({state.first});
    EXPECT_NEAR(0.99999892625817599, result.getValue(), storm::settings::getModule<storm::settings::modules::NativeEquationSolverSettings>().getPrecision());
}

TEST(FullySymbolicRationalGameSolverTest, LargeValues) {
#ifndef STORM_HAVE_SYLVAN
    GTEST_SKIP() << "Library Sylvan not available.";
#else
    // The values exceed 10^11, which must not be confused with infinity.
    storm::dd::DdType const DdType = storm::dd::DdType::Sylvan;
    using ValueType = storm::RationalNumber;
    storm::Environment env;
    auto manager(storm::dd::DdManager<DdType>::createWithDefaultEnvironment());
    auto state = manager->addMetaVariable("x", 1, 2);
    auto pl1 = manager->addMetaVariable("a", 0, 2);
    auto pl2 = manager->addMetaVariable("b", 0, 1);
    auto choice = [&](int_fast64_t x, int_fast64_t a, int_fast64_t b) {
        return manager->getEncoding(state.first, x) && manager->getEncoding(pl1.first, a) && manager->getEncoding(pl2.first, b);
    };

    // In x=1, player 1 can pick a=0, where player 2 only has b=0, or a=1, where player 2 has both choices. All choices lead to x=2.
    storm::dd::Bdd<DdType> legalChoices = choice(1, 0, 0) || choice(1, 1, 0) || choice(1, 1, 1) || choice(2, 0, 0);
    storm::dd::Add<DdType, ValueType> matrix = (legalChoices && manager->getEncoding(state.second, 2)).template toAdd<ValueType>();
    storm::dd::Bdd<DdType> states = manager->getRange(state.first);
    storm::dd::Bdd<DdType> legalPlayer1Choices = legalChoices.existsAbstract({pl2.first});
    storm::dd::Bdd<DdType> illegalPlayer1Mask = !legalPlayer1Choices && states;
    storm::dd::Bdd<DdType> illegalPlayer2Mask = !legalChoices && legalPlayer1Choices;

    // The illegal choices of x=1 have the value 1, because it is a state reward.
    auto rewards = [&](storm::dd::Bdd<DdType> const& set, std::string const& value) {
        return set.template toAdd<ValueType>() * manager->getConstant(storm::utility::convertNumber<ValueType>(value));
    };
    storm::dd::Add<DdType, ValueType> b = rewards(manager->getEncoding(state.first, 1), "1") + rewards(choice(1, 0, 0), "2000000000000") +
                                          rewards(choice(1, 1, 0), "3000000000000") + rewards(choice(1, 1, 1), "4000000000000");

    auto solver = storm::solver::SymbolicGameSolverFactory<DdType, ValueType>().create(matrix, states, illegalPlayer1Mask, illegalPlayer2Mask, {state.first},
                                                                                       {state.second}, {state}, {pl1.first}, {pl2.first});
    auto solve = [&](storm::OptimizationDirection player1, storm::OptimizationDirection player2) {
        auto result = solver->solveGame(env, player1, player2, manager->template getAddZero<ValueType>(), b);
        return (result * manager->getEncoding(state.first, 1).template toAdd<ValueType>()).sumAbstract({state.first}).getValue();
    };
    auto const min = storm::OptimizationDirection::Minimize;
    auto const max = storm::OptimizationDirection::Maximize;
    EXPECT_EQ(storm::utility::convertNumber<ValueType>(std::string("2000000000001")), solve(min, min));
    EXPECT_EQ(storm::utility::convertNumber<ValueType>(std::string("2000000000001")), solve(min, max));
    EXPECT_EQ(storm::utility::convertNumber<ValueType>(std::string("3000000000001")), solve(max, min));
    EXPECT_EQ(storm::utility::convertNumber<ValueType>(std::string("4000000000001")), solve(max, max));
#endif
}
