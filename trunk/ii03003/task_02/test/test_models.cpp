#include "models.hpp"
#include "simulation.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

struct LinearCase {
    double a;
    double b;
    std::size_t delay;
    double amplitude;
    std::vector<double> prefix;
};

class LinearSimulation : public testing::TestWithParam<LinearCase> {};

TEST_P(LinearSimulation, MatchesHandCalculatedStepsAndSteadyState) {
    const auto& p = GetParam();
    const DelayedLinearModel model(p.a, p.b, p.delay);
    const auto rows = simulate(model, InputType::Step, 100, 0.1, 0.0, p.amplitude);
    ASSERT_EQ(rows.size(), 100u);
    for (std::size_t step = 0; step < p.prefix.size(); ++step) {
        EXPECT_NEAR(rows[step].yNext, p.prefix[step], 1e-12) << "step " << step;
    }
    EXPECT_NEAR(rows.back().yNext, p.b * p.amplitude / (1.0 - p.a), 1e-10);
}

INSTANTIATE_TEST_SUITE_P(StepResponse, LinearSimulation, testing::Values(
    LinearCase{0.7, 0.5, 2, 2.0, {0.0, 0.0, 1.0, 1.7}},
    LinearCase{-0.5, 0.5, 1, 2.0, {0.0, 1.0, 0.5, 0.75}},
    LinearCase{0.0, 2.0, 3, -1.0, {0.0, 0.0, 0.0, -2.0, -2.0}},
    LinearCase{0.5, 1.0, 1, 0.0, {0.0, 0.0, 0.0}}
));

TEST(NonlinearSimulation, UsesPreviousStateAndSquaresInput) {
    const PolynomialNonlinearModel model(0.25, 0.15, 0.6);
    const auto positive = simulate(model, InputType::Step, 3, 0.1);
    const auto negative = simulate(model, InputType::Step, 3, 0.1, 0.0, -1.0);
    const std::vector<double> expected{0.6, 0.654, 0.579931566};
    for (std::size_t step = 0; step < expected.size(); ++step) {
        EXPECT_NEAR(positive[step].yNext, expected[step], 1e-12);
        EXPECT_DOUBLE_EQ(negative[step].yNext, positive[step].yNext);
    }
}

TEST(NonlinearSimulation, StaysAtRestWithZeroInput) {
    const PolynomialNonlinearModel model(0.25, 0.15, 0.6);
    const auto rows = simulate(model, InputType::Step, 5, 0.1, 0.0, 0.0);
    for (const auto& row : rows) {
        EXPECT_DOUBLE_EQ(row.yNext, 0.0);
    }
}

TEST(EulerSimulation, MatchesFirstTwoSteps) {
    const OffsetEulerModel model(0.7, 0.3);
    const auto rows = simulate(model, InputType::Step, 2, 0.1);
    EXPECT_NEAR(rows[0].yNext, 0.13, 1e-12);
    EXPECT_NEAR(rows[1].yNext, 0.2509, 1e-12);
}

TEST(EulerSimulation, ConstantBiasActsEvenWhenInputIsZero) {
    const OffsetEulerModel model(0.7, 0.3);
    EXPECT_NEAR(simulate(model, InputType::Step, 1, 0.1, 0.0, 0.0)[0].yNext,
                0.03, 1e-12);
}

TEST(EulerSimulation, ApproximatesAnalyticSolutionAtOneSecond) {
    const OffsetEulerModel model(1.0, 0.0);
    constexpr double exact = 0.6321205588285577;
    const auto coarse = simulate(model, InputType::Step, 10, 0.1);
    const auto fine = simulate(model, InputType::Step, 100, 0.01);
    EXPECT_NEAR(fine.back().yNext, exact, 0.002);
    EXPECT_GT(coarse.back().yNext, fine.back().yNext);
    EXPECT_GT(fine.back().yNext, exact);
}

class MockModel : public Model {
public:
    MOCK_METHOD(std::string, id, (), (const, override));
    MOCK_METHOD(std::string, title, (), (const, override));
    MOCK_METHOD(double, nextStep, (const SimulationState&), (const, override));
};

struct SignalCase {
    InputType type;
    std::vector<double> samples;
};

class SignalSimulation : public testing::TestWithParam<SignalCase> {};

TEST_P(SignalSimulation, PassesSamplesAndHistoryToModel) {
    const auto& p = GetParam();
    testing::StrictMock<MockModel> model;
    testing::InSequence sequence;
    for (std::size_t step = 0; step < p.samples.size(); ++step) {
        EXPECT_CALL(model, nextStep(testing::_))
            .WillOnce([&p, step](const SimulationState& state) {
                EXPECT_EQ(state.step, step);
                EXPECT_NEAR(state.u, p.samples[step], 1e-12);
                EXPECT_EQ(state.inputs.size(), step + 1);
                for (std::size_t i = 0; i < state.inputs.size() && i <= step; ++i) {
                    EXPECT_NEAR(state.inputs[i], p.samples[i], 1e-12);
                }
                return state.u;
            });
    }
    const auto rows = simulate(model, p.type, p.samples.size(), 0.1, 0.0, 2.0);
    ASSERT_EQ(rows.size(), p.samples.size());
    for (std::size_t step = 0; step < rows.size(); ++step) {
        EXPECT_NEAR(rows[step].input, p.samples[step], 1e-12);
        EXPECT_NEAR(rows[step].yNext, p.samples[step], 1e-12);
    }
}

INSTANTIATE_TEST_SUITE_P(InputModes, SignalSimulation, testing::Values(
    SignalCase{InputType::Step, {2.0, 2.0, 2.0}},
    SignalCase{InputType::Impulse, {2.0, 0.0, 0.0}},
    SignalCase{InputType::Harmonic, {0.0, 1.682941969615793, 1.8185948536513634}}
));

TEST(Simulation, RejectsInvalidSettings) {
    const OffsetEulerModel model(0.7, 0.3);
    const double inf = std::numeric_limits<double>::infinity();
    EXPECT_THROW(simulate(model, InputType::Step, 0, 0.1), std::invalid_argument);
    EXPECT_THROW(simulate(model, InputType::Step, 1, 0.0), std::invalid_argument);
    EXPECT_THROW(simulate(model, InputType::Step, 1, inf), std::invalid_argument);
    EXPECT_THROW(simulate(model, InputType::Step, 1, 0.1, inf), std::invalid_argument);
    EXPECT_THROW(simulate(model, InputType::Step, 1, 0.1, 0.0, inf), std::invalid_argument);
}

TEST(Simulation, ReportsDivergence) {
    const PolynomialNonlinearModel model(1.0, 0.15, 0.6);
    EXPECT_THROW(simulate(model, InputType::Step, 1, 0.1, 1e200), std::runtime_error);
}

TEST(Export, UsesDistinctModelIdentifiersAndTitles) {
    const DelayedLinearModel linear(0.7, 0.5, 2);
    const PolynomialNonlinearModel nonlinear(0.25, 0.15, 0.6);
    const OffsetEulerModel euler(0.7, 0.3);
    EXPECT_EQ(linear.id(), "model_1_2");
    EXPECT_EQ(nonlinear.id(), "model_2_6");
    EXPECT_EQ(euler.id(), "model_3_10");
    EXPECT_THAT(linear.title(), testing::HasSubstr("1.2"));
    EXPECT_THAT(nonlinear.title(), testing::HasSubstr("2.6"));
    EXPECT_THAT(euler.title(), testing::HasSubstr("3.10"));
}

TEST(Export, WritesCsvAndSvg) {
    const OffsetEulerModel model(0.7, 0.3);
    const auto rows = simulate(model, InputType::Step, 1, 0.1);
    const std::filesystem::path csv = "test_export.csv";
    const std::filesystem::path svg = "test_export.svg";
    writeCsv(csv, rows);
    writeSvg(svg, model, rows, inputName(InputType::Step), "#123456");

    std::ifstream csvFile(csv);
    std::ifstream svgFile(svg);
    const std::string csvText((std::istreambuf_iterator<char>(csvFile)),
                              std::istreambuf_iterator<char>());
    const std::string svgText((std::istreambuf_iterator<char>(svgFile)),
                              std::istreambuf_iterator<char>());
    csvFile.close();
    svgFile.close();
    std::filesystem::remove(csv);
    std::filesystem::remove(svg);

    EXPECT_THAT(csvText, testing::HasSubstr("0,1,0,0.13"));
    EXPECT_THAT(svgText, testing::HasSubstr("<svg"));
    EXPECT_THAT(svgText, testing::HasSubstr("Model 3.10 (Euler method)"));
}

} // namespace

