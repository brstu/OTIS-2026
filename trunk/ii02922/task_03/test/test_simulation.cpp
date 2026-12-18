#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Model1_1.h"
#include "PIDController.h"
#include "Simulation.h"

namespace fs = std::filesystem;

namespace {

constexpr double kTol = 1e-9;

SimulationSample makeSample(int tau, double w, double y, double u = 0.0) {
    return SimulationSample{tau, w, w - y, u, y};
}

double nanValue() {
    return std::numeric_limits<double>::quiet_NaN();
}

SimulationRequest fixedRequest(double w, int steps, double epsilon = 0.05) {
    SimulationRequest request;
    request.setpoint = w;
    request.mode = SimulationMode::FixedSteps;
    request.steps = steps;
    request.epsilon = epsilon;
    request.maxSteps = steps;
    request.dt = 1.0;
    return request;
}

SimulationRequest untilRequest(double w, double epsilon, int maxSteps) {
    SimulationRequest request;
    request.setpoint = w;
    request.mode = SimulationMode::UntilError;
    request.epsilon = epsilon;
    request.maxSteps = maxSteps;
    request.steps = 0;
    request.dt = 1.0;
    return request;
}

/// Путь во временном каталоге с уникальным именем файла.
fs::path tempFile(const std::string& name) {
    return fs::temp_directory_path() / ("otis_lab3_test_" + name);
}

}  // namespace

// ---------------------------------------------------------------------------
// Валидация параметров запроса
// ---------------------------------------------------------------------------

TEST(SimulationTest, RejectsInvalidRequestParameters) {
    Model1_1 plant;
    PIDController controller(1.0, 0.1, 0.0, 1.0, -100.0, 100.0);

    SimulationRequest request = fixedRequest(10.0, 10);

    request.setpoint = nanValue();
    EXPECT_THROW(ClosedLoopSimulator::run(plant, controller, request),
                 std::invalid_argument);

    request = fixedRequest(10.0, 10);
    request.epsilon = 0.0;
    EXPECT_THROW(ClosedLoopSimulator::run(plant, controller, request),
                 std::invalid_argument);

    request = fixedRequest(10.0, 10);
    request.epsilon = -0.1;
    EXPECT_THROW(ClosedLoopSimulator::run(plant, controller, request),
                 std::invalid_argument);

    request = fixedRequest(10.0, 10);
    request.dt = 0.0;
    EXPECT_THROW(ClosedLoopSimulator::run(plant, controller, request),
                 std::invalid_argument);

    request = fixedRequest(10.0, 10);
    request.dt = -1.0;
    EXPECT_THROW(ClosedLoopSimulator::run(plant, controller, request),
                 std::invalid_argument);

    request = fixedRequest(10.0, -1);
    EXPECT_THROW(ClosedLoopSimulator::run(plant, controller, request),
                 std::invalid_argument);

    request = untilRequest(10.0, 0.05, 0);
    EXPECT_THROW(ClosedLoopSimulator::run(plant, controller, request),
                 std::invalid_argument);

    request = untilRequest(10.0, 0.05, -5);
    EXPECT_THROW(ClosedLoopSimulator::run(plant, controller, request),
                 std::invalid_argument);
}

// ---------------------------------------------------------------------------
// Режим А: фиксированное число шагов
// ---------------------------------------------------------------------------

TEST(SimulationTest, ModeARunsExactNumberOfSteps) {
    Model1_1 plant;
    PIDController controller(0.5, 0.126, 0.0, 1.0, -100.0, 100.0);

    const SimulationResult result =
        ClosedLoopSimulator::run(plant, controller, fixedRequest(10.0, 50));

    EXPECT_FALSE(result.stoppedByEpsilon);
    EXPECT_EQ(result.stepsExecuted, 50);
    EXPECT_EQ(result.metrics.steps, 50);
    ASSERT_EQ(result.samples.size(), 51u);

    // Строки соответствуют tau = 0..n.
    for (std::size_t i = 0; i < result.samples.size(); ++i) {
        const SimulationSample& s = result.samples[i];
        EXPECT_EQ(s.tau, static_cast<int>(i));
        EXPECT_DOUBLE_EQ(s.setpoint, 10.0);
        EXPECT_NEAR(s.error, s.setpoint - s.output, kTol);
        EXPECT_GE(s.control, -100.0);
        EXPECT_LE(s.control, 100.0);
    }

    // Начальное состояние: y(0) = 0, e(0) = w.
    EXPECT_DOUBLE_EQ(result.samples.front().output, 0.0);
    EXPECT_DOUBLE_EQ(result.samples.front().error, 10.0);

    // Каждая следующая строка — результат шага объекта от управления
    // предыдущей строки: y(tau) = 0.8*y(tau-1) + 1.0*u(tau-1).
    for (std::size_t i = 1; i < result.samples.size(); ++i) {
        const double expectedY = 0.8 * result.samples[i - 1].output +
                                 1.0 * result.samples[i - 1].control;
        EXPECT_NEAR(result.samples[i].output, expectedY, kTol);
    }

    // Настроенный ПИ-регулятор приводит систему в допуск за 50 шагов.
    EXPECT_TRUE(result.metrics.settled);
    EXPECT_LE(std::fabs(result.samples.back().error), 0.05);
    EXPECT_NEAR(result.metrics.finalOutput, 10.0, 0.05);
    EXPECT_LT(result.metrics.overshootPercent, 1.0);
}

TEST(SimulationTest, ModeAWithZeroStepsReturnsSingleInitialSample) {
    Model1_1 plant;
    PIDController controller(1.0, 0.0, 0.0, 1.0, -100.0, 100.0);

    const SimulationResult result =
        ClosedLoopSimulator::run(plant, controller, fixedRequest(7.0, 0));

    EXPECT_FALSE(result.stoppedByEpsilon);
    EXPECT_EQ(result.stepsExecuted, 0);
    ASSERT_EQ(result.samples.size(), 1u);
    EXPECT_EQ(result.samples[0].tau, 0);
    EXPECT_DOUBLE_EQ(result.samples[0].output, 0.0);
    EXPECT_DOUBLE_EQ(result.samples[0].error, 7.0);
    EXPECT_DOUBLE_EQ(result.samples[0].control, 7.0);
}

TEST(SimulationTest, ControlRespectsLimitsInClosedLoop) {
    Model1_1 plant;
    PIDController controller(100.0, 10.0, 1.0, 1.0, -5.0, 5.0);

    const SimulationResult result =
        ClosedLoopSimulator::run(plant, controller, fixedRequest(50.0, 30));

    bool anySaturated = false;
    for (const SimulationSample& s : result.samples) {
        EXPECT_GE(s.control, -5.0);
        EXPECT_LE(s.control, 5.0);
        if (std::fabs(s.control) >= 5.0 - kTol) {
            anySaturated = true;
        }
    }
    EXPECT_TRUE(anySaturated);
}

// ---------------------------------------------------------------------------
// Режим Б: до достижения |e| < epsilon
// ---------------------------------------------------------------------------

TEST(SimulationTest, ModeBStopsAtFirstSampleInsideEpsilon) {
    Model1_1 plant;
    PIDController controller(0.5, 0.126, 0.0, 1.0, -100.0, 100.0);

    const double epsilon = 0.05;
    const SimulationResult resultB = ClosedLoopSimulator::run(
        plant, controller, untilRequest(10.0, epsilon, 1000));

    EXPECT_TRUE(resultB.stoppedByEpsilon);
    ASSERT_GE(resultB.samples.size(), 2u);
    EXPECT_EQ(resultB.samples.size(),
              static_cast<std::size_t>(resultB.stepsExecuted) + 1u);

    // Последняя строка — первая, где |e| < epsilon.
    const SimulationSample& last = resultB.samples.back();
    EXPECT_LT(std::fabs(last.error), epsilon);

    // На всех предыдущих шагах ошибка ещё не входила в допуск.
    for (std::size_t i = 0; i + 1 < resultB.samples.size(); ++i) {
        EXPECT_GE(std::fabs(resultB.samples[i].error), epsilon);
    }

    // Тот же процесс в режиме А на том же числе шагов совпадает построчно.
    const SimulationResult resultA = ClosedLoopSimulator::run(
        plant, controller, fixedRequest(10.0, resultB.stepsExecuted));

    ASSERT_EQ(resultA.samples.size(), resultB.samples.size());
    for (std::size_t i = 0; i < resultA.samples.size(); ++i) {
        EXPECT_EQ(resultA.samples[i].tau, resultB.samples[i].tau);
        EXPECT_DOUBLE_EQ(resultA.samples[i].setpoint,
                         resultB.samples[i].setpoint);
        EXPECT_DOUBLE_EQ(resultA.samples[i].error, resultB.samples[i].error);
        EXPECT_DOUBLE_EQ(resultA.samples[i].control,
                         resultB.samples[i].control);
        EXPECT_DOUBLE_EQ(resultA.samples[i].output, resultB.samples[i].output);
    }

    // Для стабильного процесса момент входа в допуск и есть время
    // переходного процесса.
    EXPECT_TRUE(resultB.metrics.settled);
    EXPECT_EQ(resultB.metrics.settlingStep, resultB.stepsExecuted);
    EXPECT_DOUBLE_EQ(resultB.metrics.settlingTime,
                     static_cast<double>(resultB.stepsExecuted));
}

TEST(SimulationTest, ModeBStopsImmediatelyWhenErrorAlreadyInsideEpsilon) {
    Model1_1 plant;
    PIDController controller(1.0, 0.0, 0.0, 1.0, -100.0, 100.0);

    const SimulationResult result =
        ClosedLoopSimulator::run(plant, controller, untilRequest(0.0, 0.05, 10));

    EXPECT_TRUE(result.stoppedByEpsilon);
    EXPECT_EQ(result.stepsExecuted, 0);
    ASSERT_EQ(result.samples.size(), 1u);
    EXPECT_DOUBLE_EQ(result.samples[0].error, 0.0);
    EXPECT_TRUE(result.metrics.settled);
    EXPECT_EQ(result.metrics.settlingStep, 0);
}

TEST(SimulationTest, ModeBHitsEmergencyLimitWhenErrorNeverDecays) {
    Model1_1 plant;
    PIDController controller(0.0, 0.0, 0.0, 1.0, -100.0, 100.0);

    const SimulationResult result =
        ClosedLoopSimulator::run(plant, controller, untilRequest(10.0, 0.05, 5));

    EXPECT_FALSE(result.stoppedByEpsilon);
    EXPECT_EQ(result.stepsExecuted, 5);
    ASSERT_EQ(result.samples.size(), 6u);
    EXPECT_DOUBLE_EQ(result.samples.back().error, 10.0);
    EXPECT_FALSE(result.metrics.settled);
    EXPECT_EQ(result.metrics.settlingStep, 5);
    EXPECT_EQ(result.metrics.steps, 5);
}

// ---------------------------------------------------------------------------
// Показатели качества
// ---------------------------------------------------------------------------

TEST(SimulationTest, ComputeMetricsCalculatesQualityIndicators) {
    // w = 10; выходы: 0, 12, 9.98, 10.01, 9.999.
    const std::vector<SimulationSample> samples = {
        makeSample(0, 10.0, 0.0),
        makeSample(1, 10.0, 12.0),
        makeSample(2, 10.0, 9.98),
        makeSample(3, 10.0, 10.01),
        makeSample(4, 10.0, 9.999),
    };

    const QualityMetrics metrics =
        ClosedLoopSimulator::computeMetrics(samples, 0.05, 1.0);

    EXPECT_NEAR(metrics.overshootPercent, 20.0, kTol);
    EXPECT_TRUE(metrics.settled);
    EXPECT_EQ(metrics.settlingStep, 2);
    EXPECT_NEAR(metrics.settlingTime, 2.0, kTol);
    EXPECT_NEAR(metrics.steadyError, 0.001, kTol);
    EXPECT_NEAR(metrics.maxOutput, 12.0, kTol);
    EXPECT_NEAR(metrics.finalOutput, 9.999, kTol);
    EXPECT_EQ(metrics.steps, 4);

    const double expectedIae = 10.0 + 2.0 + 0.02 + 0.01 + 0.001;
    EXPECT_NEAR(metrics.iae, expectedIae, kTol);

    // При dt = 2 интеграл и время масштабируются шагом.
    const QualityMetrics scaled =
        ClosedLoopSimulator::computeMetrics(samples, 0.05, 2.0);
    EXPECT_NEAR(scaled.iae, 2.0 * expectedIae, kTol);
    EXPECT_NEAR(scaled.settlingTime, 4.0, kTol);
    EXPECT_EQ(scaled.settlingStep, 2);
}

TEST(SimulationTest, ComputeMetricsHandlesNotSettledProcess) {
    const std::vector<SimulationSample> samples = {
        makeSample(0, 10.0, 0.0),
        makeSample(1, 10.0, 5.0),
        makeSample(2, 10.0, 8.0),
    };

    const QualityMetrics metrics =
        ClosedLoopSimulator::computeMetrics(samples, 0.05, 1.0);

    EXPECT_FALSE(metrics.settled);
    EXPECT_EQ(metrics.settlingStep, 2);
    EXPECT_NEAR(metrics.settlingTime, 2.0, kTol);
    EXPECT_NEAR(metrics.steadyError, 2.0, kTol);
    EXPECT_NEAR(metrics.iae, 10.0 + 5.0 + 2.0, kTol);
    EXPECT_NEAR(metrics.overshootPercent, 0.0, kTol);
    EXPECT_NEAR(metrics.maxOutput, 8.0, kTol);
    EXPECT_NEAR(metrics.finalOutput, 8.0, kTol);
}

TEST(SimulationTest, ComputeMetricsHandlesNegativeAndZeroSetpoint) {
    const std::vector<SimulationSample> negative = {
        makeSample(0, -10.0, 0.0),
        makeSample(1, -10.0, -12.0),
        makeSample(2, -10.0, -9.9),
    };
    const QualityMetrics negMetrics =
        ClosedLoopSimulator::computeMetrics(negative, 0.05, 1.0);
    EXPECT_NEAR(negMetrics.overshootPercent, 20.0, kTol);
    EXPECT_FALSE(negMetrics.settled);
    EXPECT_NEAR(negMetrics.steadyError, 0.1, kTol);

    const std::vector<SimulationSample> zero = {
        makeSample(0, 0.0, 0.0),
        makeSample(1, 0.0, 0.3),
    };
    const QualityMetrics zeroMetrics =
        ClosedLoopSimulator::computeMetrics(zero, 0.05, 1.0);
    EXPECT_DOUBLE_EQ(zeroMetrics.overshootPercent, 0.0);
    EXPECT_FALSE(zeroMetrics.settled);
}

TEST(SimulationTest, ComputeMetricsOnEmptySamplesReturnsDefaults) {
    const QualityMetrics metrics =
        ClosedLoopSimulator::computeMetrics({}, 0.05, 1.0);

    EXPECT_DOUBLE_EQ(metrics.overshootPercent, 0.0);
    EXPECT_EQ(metrics.settlingStep, 0);
    EXPECT_DOUBLE_EQ(metrics.settlingTime, 0.0);
    EXPECT_DOUBLE_EQ(metrics.steadyError, 0.0);
    EXPECT_DOUBLE_EQ(metrics.iae, 0.0);
    EXPECT_DOUBLE_EQ(metrics.maxOutput, 0.0);
    EXPECT_DOUBLE_EQ(metrics.finalOutput, 0.0);
    EXPECT_FALSE(metrics.settled);
    EXPECT_EQ(metrics.steps, 0);
}

// ---------------------------------------------------------------------------
// Вывод: строгая таблица и CSV
// ---------------------------------------------------------------------------

TEST(SimulationTest, ModeNameReturnsReadableDescription) {
    EXPECT_EQ(ClosedLoopSimulator::modeName(SimulationMode::FixedSteps),
              "A (fixed steps)");
    EXPECT_EQ(ClosedLoopSimulator::modeName(SimulationMode::UntilError),
              "B (until |e| < eps)");
}

TEST(SimulationTest, PrintTablePrintsHeaderAndRows) {
    Model1_1 plant;
    PIDController controller(1.0, 0.0, 0.0, 1.0, -100.0, 100.0);
    const SimulationResult result =
        ClosedLoopSimulator::run(plant, controller, fixedRequest(5.0, 2));

    std::ostringstream os;
    result.printTable(os);
    const std::string text = os.str();

    EXPECT_NE(text.find("tau"), std::string::npos);
    EXPECT_NE(text.find("w"), std::string::npos);
    EXPECT_NE(text.find("e(tau)"), std::string::npos);
    EXPECT_NE(text.find("u(tau)"), std::string::npos);
    EXPECT_NE(text.find("y(tau)"), std::string::npos);

    // 3 строки данных (tau = 0, 1, 2) и 5 числовых колонок в каждой.
    std::istringstream lines(text);
    std::string line;
    int dataRows = 0;
    bool inData = false;
    while (std::getline(lines, line)) {
        if (line.find("------+") != std::string::npos) {
            inData = true;
            continue;
        }
        if (inData && !line.empty()) {
            ++dataRows;
            std::size_t separators = 0;
            for (char c : line) {
                if (c == '|') {
                    ++separators;
                }
            }
            EXPECT_EQ(separators, 4u) << "строка: " << line;
        }
    }
    EXPECT_EQ(dataRows, 3);
}

TEST(SimulationTest, WriteCsvCreatesFileWithHeaderAndSemicolonDelimiter) {
    Model1_1 plant;
    PIDController controller(1.0, 0.5, 0.0, 1.0, -100.0, 100.0);
    const SimulationResult result =
        ClosedLoopSimulator::run(plant, controller, fixedRequest(5.0, 3));

    const fs::path path = tempFile("simulation.csv");
    std::error_code ec;
    fs::remove(path, ec);

    ASSERT_NO_THROW(result.writeCsv(path.string()));
    ASSERT_TRUE(fs::exists(path));

    std::ifstream in(path);
    std::string line;
    std::vector<std::string> lines;
    while (std::getline(in, line)) {
        lines.push_back(line);
    }

    // Заголовок + 4 строки (tau = 0..3).
    ASSERT_EQ(lines.size(), 5u);
    EXPECT_EQ(lines[0], "t;w;e;u;y");

    for (std::size_t i = 1; i < lines.size(); ++i) {
        std::istringstream row(lines[i]);
        std::string cell;
        std::vector<std::string> cells;
        while (std::getline(row, cell, ';')) {
            cells.push_back(cell);
        }
        EXPECT_EQ(cells.size(), 5u) << "строка: " << lines[i];
        EXPECT_EQ(cells[0], std::to_string(i - 1));
        // Десятичный разделитель — точка, разделитель колонок — ';'.
        EXPECT_EQ(cells[1].find(','), std::string::npos);
        EXPECT_EQ(cells[4].find(','), std::string::npos);
    }

    fs::remove(path, ec);
}

TEST(SimulationTest, WriteCsvThrowsWhenFileCannotBeOpened) {
    Model1_1 plant;
    PIDController controller(1.0, 0.0, 0.0, 1.0, -100.0, 100.0);
    const SimulationResult result =
        ClosedLoopSimulator::run(plant, controller, fixedRequest(5.0, 1));

    const fs::path directory = tempFile("missing_directory_xyz");
    std::error_code ec;
    fs::remove_all(directory, ec);
    const fs::path invalidPath = directory / "nested" / "out.csv";

    EXPECT_THROW(result.writeCsv(invalidPath.string()), std::runtime_error);
}
