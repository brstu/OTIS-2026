#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>

#include "AutoTuner.h"
#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"
#include "PIDController.h"
#include "Simulation.h"

namespace {

constexpr double kTol = 1e-9;

double nanValue() {
    return std::numeric_limits<double>::quiet_NaN();
}

QualityMetrics sampleMetrics() {
    QualityMetrics metrics;
    metrics.iae = 10.0;
    metrics.settlingTime = 5.0;
    metrics.settlingStep = 5;
    metrics.steadyError = 0.1;
    metrics.overshootPercent = 12.0;
    metrics.settled = true;
    return metrics;
}

TuningConfig balancedConfig() {
    TuningConfig config;
    config.dt = 1.0;
    config.uMin = -100.0;
    config.uMax = 100.0;
    config.horizon = 200;
    config.epsilon = 0.05;
    config.criterion = TuningCriterion::Balanced;
    return config;
}

}  // namespace

// ---------------------------------------------------------------------------
// Критериальная функция и имена критериев
// ---------------------------------------------------------------------------

TEST(AutoTunerTest, CriterionNames) {
    EXPECT_EQ(AutoTuner::criterionName(TuningCriterion::Balanced), "Balanced");
    EXPECT_EQ(AutoTuner::criterionName(TuningCriterion::Fast), "Fast");
    EXPECT_EQ(AutoTuner::criterionName(TuningCriterion::Accurate), "Accurate");
    EXPECT_EQ(AutoTuner::criterionName(TuningCriterion::Smooth), "Smooth");
}

TEST(AutoTunerTest, CostUsesProfileWeightsAndPenalties) {
    const QualityMetrics m = sampleMetrics();

    // Balanced: 1*10 + 1*5 + 20*0.1 + 5*max(0, 12-10) = 10+5+2+10 = 27.
    EXPECT_NEAR(AutoTuner::cost(m, TuningCriterion::Balanced), 27.0, kTol);

    // Fast: 0.5*10 + 3*5 + 10*0.1 + 1*max(0, 12-15) = 5+15+1 = 21.
    EXPECT_NEAR(AutoTuner::cost(m, TuningCriterion::Fast), 21.0, kTol);

    // Accurate: 3*10 + 0.5*5 + 50*0.1 + 5*max(0, 12-5) = 30+2.5+5+35 = 72.5.
    EXPECT_NEAR(AutoTuner::cost(m, TuningCriterion::Accurate), 72.5, kTol);

    // Smooth: 1*10 + 1*5 + 20*0.1 + 8*max(0, 12-2) = 10+5+2+80 = 97.
    EXPECT_NEAR(AutoTuner::cost(m, TuningCriterion::Smooth), 97.0, kTol);
}

TEST(AutoTunerTest, CostAddsPenaltyForUnsettledProcess) {
    QualityMetrics settled = sampleMetrics();
    settled.overshootPercent = 0.0;  // без превышения лимитов
    // Balanced: 10 + 5 + 2 = 17.
    EXPECT_NEAR(AutoTuner::cost(settled, TuningCriterion::Balanced), 17.0, kTol);

    QualityMetrics unstable = settled;
    unstable.settled = false;
    EXPECT_NEAR(AutoTuner::cost(unstable, TuningCriterion::Balanced),
                1017.0, kTol);
    EXPECT_NEAR(AutoTuner::cost(unstable, TuningCriterion::Fast),
                1021.0, kTol);
}

// ---------------------------------------------------------------------------
// Оценка одного варианта коэффициентов
// ---------------------------------------------------------------------------

TEST(AutoTunerTest, EvaluateMatchesDirectClosedLoopSimulation) {
    Model1_1 plant;
    const TuningConfig config = balancedConfig();

    const QualityMetrics tuned =
        AutoTuner::evaluate(plant, 0.5, 0.126, 0.0, 10.0, config);

    PIDController controller(0.5, 0.126, 0.0, config.dt, config.uMin,
                             config.uMax);
    SimulationRequest request;
    request.setpoint = 10.0;
    request.mode = SimulationMode::FixedSteps;
    request.steps = config.horizon;
    request.epsilon = config.epsilon;
    request.maxSteps = config.horizon;
    request.dt = config.dt;
    const SimulationResult direct =
        ClosedLoopSimulator::run(plant, controller, request);

    EXPECT_EQ(tuned.settled, direct.metrics.settled);
    EXPECT_EQ(tuned.settlingStep, direct.metrics.settlingStep);
    EXPECT_NEAR(tuned.overshootPercent, direct.metrics.overshootPercent, kTol);
    EXPECT_NEAR(tuned.steadyError, direct.metrics.steadyError, kTol);
    EXPECT_NEAR(tuned.iae, direct.metrics.iae, kTol);
    EXPECT_NEAR(tuned.maxOutput, direct.metrics.maxOutput, kTol);
    EXPECT_NEAR(tuned.finalOutput, direct.metrics.finalOutput, kTol);

    EXPECT_TRUE(tuned.settled);
    EXPECT_LE(tuned.settlingStep, 10);
    EXPECT_LE(std::fabs(tuned.steadyError), config.epsilon);
    EXPECT_LT(tuned.overshootPercent, 1.0);
}

TEST(AutoTunerTest, EvaluateValidatesConfig) {
    Model1_1 plant;

    TuningConfig config = balancedConfig();
    config.horizon = 0;
    EXPECT_THROW(AutoTuner::evaluate(plant, 0.5, 0.1, 0.0, 10.0, config),
                 std::invalid_argument);

    config = balancedConfig();
    config.epsilon = 0.0;
    EXPECT_THROW(AutoTuner::evaluate(plant, 0.5, 0.1, 0.0, 10.0, config),
                 std::invalid_argument);

    config = balancedConfig();
    config.epsilon = -0.01;
    EXPECT_THROW(AutoTuner::evaluate(plant, 0.5, 0.1, 0.0, 10.0, config),
                 std::invalid_argument);

    // Некорректные коэффициенты доходят до PIDController и отклоняются им.
    config = balancedConfig();
    EXPECT_THROW(
        AutoTuner::evaluate(plant, nanValue(), 0.1, 0.0, 10.0, config),
        std::invalid_argument);
}

// ---------------------------------------------------------------------------
// Последовательный подбор коэффициентов
// ---------------------------------------------------------------------------

TEST(AutoTunerTest, TuneValidatesInput) {
    Model1_1 plant;
    const TuningConfig config = balancedConfig();

    EXPECT_THROW(AutoTuner::tune(plant, nanValue(), config),
                 std::invalid_argument);

    TuningConfig bad = config;
    bad.horizon = 0;
    EXPECT_THROW(AutoTuner::tune(plant, 10.0, bad), std::invalid_argument);

    bad = config;
    bad.epsilon = 0.0;
    EXPECT_THROW(AutoTuner::tune(plant, 10.0, bad), std::invalid_argument);
}

TEST(AutoTunerTest, BalancedTuningOfModel11FindsExpectedGains) {
    Model1_1 plant;
    const TuningResult result =
        AutoTuner::tune(plant, 10.0, balancedConfig());

    EXPECT_EQ(result.criterion, TuningCriterion::Balanced);

    // Результат покоординатного подбора: Kp = 0.5, Ki = 0.126, Kd = 0.
    EXPECT_NEAR(result.kp, 0.5, kTol);
    EXPECT_NEAR(result.ki, 0.126, kTol);
    EXPECT_NEAR(result.kd, 0.0, kTol);

    ASSERT_EQ(result.stages.size(), 5u);
    EXPECT_EQ(result.stages[0].stage, "P: Kp");
    EXPECT_EQ(result.stages[0].parameter, "Kp");
    EXPECT_EQ(result.stages[1].stage, "PI: Ki");
    EXPECT_EQ(result.stages[1].parameter, "Ki");
    EXPECT_EQ(result.stages[2].stage, "PI: Kp refine");
    EXPECT_EQ(result.stages[2].parameter, "Kp");
    EXPECT_EQ(result.stages[3].stage, "PI: Ki refine");
    EXPECT_EQ(result.stages[3].parameter, "Ki");
    EXPECT_EQ(result.stages[4].stage, "PID: Kd");
    EXPECT_EQ(result.stages[4].parameter, "Kd");

    EXPECT_GT(result.evaluations, 100);
    EXPECT_EQ(result.evaluations, static_cast<int>(result.candidates.size()));

    // Итоговые коэффициенты и метрики совпадают с последним этапом.
    const TuningStage& lastStage = result.stages.back();
    EXPECT_DOUBLE_EQ(lastStage.kp, result.kp);
    EXPECT_DOUBLE_EQ(lastStage.ki, result.ki);
    EXPECT_DOUBLE_EQ(lastStage.kd, result.kd);
    EXPECT_EQ(lastStage.metrics.settlingStep, result.metrics.settlingStep);
    EXPECT_NEAR(lastStage.metrics.iae, result.metrics.iae, kTol);
    EXPECT_NEAR(result.bestCost,
                AutoTuner::cost(result.metrics, TuningCriterion::Balanced),
                kTol);

    // Процесс устойчив и укладывается в допуск epsilon = 0.05.
    EXPECT_TRUE(result.metrics.settled);
    EXPECT_LE(std::fabs(result.metrics.steadyError), 0.05);
    EXPECT_LE(result.metrics.settlingStep, 10);
    EXPECT_LT(result.metrics.overshootPercent, 1.0);
    EXPECT_NEAR(result.metrics.finalOutput, 10.0, 0.05);
}

TEST(AutoTunerTest, TraceMarksExactlyOneBestCandidatePerStage) {
    Model1_1 plant;
    const TuningResult result =
        AutoTuner::tune(plant, 10.0, balancedConfig());

    ASSERT_EQ(result.stages.size(), 5u);
    ASSERT_FALSE(result.candidates.empty());

    std::set<int> stagesSeen;
    int bestFlags = 0;
    for (const TuningCandidate& candidate : result.candidates) {
        EXPECT_GE(candidate.stageIndex, 0);
        EXPECT_LT(candidate.stageIndex, 5);
        EXPECT_GE(candidate.kp, 0.0);
        EXPECT_GE(candidate.ki, 0.0);
        EXPECT_GE(candidate.kd, 0.0);
        EXPECT_TRUE(std::isfinite(candidate.cost));
        stagesSeen.insert(candidate.stageIndex);
        if (candidate.bestInStage) {
            ++bestFlags;
        }
    }
    EXPECT_EQ(stagesSeen.size(), 5u);
    EXPECT_EQ(bestFlags, 5);

    // В каждом этапе ровно один лучший кандидат, и его стоимость
    // минимальна среди всех кандидатов этапа.
    for (int stageIndex = 0; stageIndex < 5; ++stageIndex) {
        double minCost = std::numeric_limits<double>::infinity();
        int bestCount = 0;
        const TuningCandidate* best = nullptr;
        for (const TuningCandidate& candidate : result.candidates) {
            if (candidate.stageIndex != stageIndex) {
                continue;
            }
            minCost = std::min(minCost, candidate.cost);
            if (candidate.bestInStage) {
                ++bestCount;
                best = &candidate;
            }
        }
        EXPECT_EQ(bestCount, 1) << "этап " << stageIndex;
        ASSERT_NE(best, nullptr) << "этап " << stageIndex;
        EXPECT_NEAR(best->cost, minCost, kTol) << "этап " << stageIndex;
        EXPECT_NEAR(best->cost, result.stages[stageIndex].cost, kTol)
            << "этап " << stageIndex;
        EXPECT_DOUBLE_EQ(best->value, result.stages[stageIndex].value)
            << "этап " << stageIndex;
        EXPECT_EQ(best->stage, result.stages[stageIndex].stage);
    }
}

TEST(AutoTunerTest, TuningIsDeterministic) {
    Model1_1 plant;
    const TuningConfig config = balancedConfig();

    const TuningResult first = AutoTuner::tune(plant, 10.0, config);
    const TuningResult second = AutoTuner::tune(plant, 10.0, config);

    EXPECT_DOUBLE_EQ(first.kp, second.kp);
    EXPECT_DOUBLE_EQ(first.ki, second.ki);
    EXPECT_DOUBLE_EQ(first.kd, second.kd);
    EXPECT_DOUBLE_EQ(first.bestCost, second.bestCost);
    EXPECT_EQ(first.evaluations, second.evaluations);
    ASSERT_EQ(first.candidates.size(), second.candidates.size());
    for (std::size_t i = 0; i < first.candidates.size(); ++i) {
        EXPECT_DOUBLE_EQ(first.candidates[i].cost, second.candidates[i].cost);
    }
}

TEST(AutoTunerTest, BalancedTuningOfModel25FindsExpectedGains) {
    Model2_5 plant;
    const TuningResult result =
        AutoTuner::tune(plant, 6.0, balancedConfig());

    // Для нелинейной модели с насыщением по управлению: Kp = 2.0,
    // Ki = 0.0579, Kd = 0.
    EXPECT_NEAR(result.kp, 2.0, kTol);
    EXPECT_NEAR(result.ki, 0.0579, kTol);
    EXPECT_NEAR(result.kd, 0.0, kTol);
    EXPECT_TRUE(result.metrics.settled);
    EXPECT_LE(std::fabs(result.metrics.steadyError), 0.05);
    EXPECT_NEAR(result.metrics.finalOutput, 6.0, 0.05);
    EXPECT_LT(result.metrics.overshootPercent, 1.0);
    EXPECT_EQ(result.stages.size(), 5u);
}

TEST(AutoTunerTest, BalancedTuningOfModel39FindsExpectedGains) {
    Model3_9 plant;
    const TuningResult result =
        AutoTuner::tune(plant, 10.0, balancedConfig());

    // Для интегрирующей модели с ограничением скорости (tanh) подбирается
    // дифференциальная составляющая: Kp = 1.5, Ki = 0, Kd = 0.07.
    EXPECT_NEAR(result.kp, 1.5, kTol);
    EXPECT_NEAR(result.ki, 0.0, kTol);
    EXPECT_NEAR(result.kd, 0.07, kTol);
    EXPECT_TRUE(result.metrics.settled);
    EXPECT_LE(std::fabs(result.metrics.steadyError), 0.05);
    EXPECT_NEAR(result.metrics.finalOutput, 10.0, 0.05);
    EXPECT_LT(result.metrics.overshootPercent, 1.0);
    EXPECT_EQ(result.stages.size(), 5u);
}

TEST(AutoTunerTest, AllCriteriaProduceValidTuningForEachPlant) {
    Model1_1 model11;
    Model2_5 model25;
    Model3_9 model39;

    const TuningCriterion criteria[] = {
        TuningCriterion::Balanced, TuningCriterion::Fast,
        TuningCriterion::Accurate, TuningCriterion::Smooth};

    for (TuningCriterion criterion : criteria) {
        TuningConfig config = balancedConfig();
        config.criterion = criterion;

        const TuningResult r11 = AutoTuner::tune(model11, 10.0, config);
        const TuningResult r25 = AutoTuner::tune(model25, 6.0, config);
        const TuningResult r39 = AutoTuner::tune(model39, 10.0, config);

        for (const TuningResult* r : {&r11, &r25, &r39}) {
            EXPECT_EQ(r->criterion, criterion);
            EXPECT_EQ(r->stages.size(), 5u);
            EXPECT_GT(r->evaluations, 0);
            EXPECT_EQ(r->evaluations, static_cast<int>(r->candidates.size()));
            EXPECT_GE(r->kp, 0.0);
            EXPECT_GE(r->ki, 0.0);
            EXPECT_GE(r->kd, 0.0);
            EXPECT_TRUE(std::isfinite(r->kp));
            EXPECT_TRUE(std::isfinite(r->ki));
            EXPECT_TRUE(std::isfinite(r->kd));
            EXPECT_TRUE(std::isfinite(r->bestCost));
            EXPECT_NEAR(r->bestCost, AutoTuner::cost(r->metrics, criterion),
                        kTol);
        }
    }
}
