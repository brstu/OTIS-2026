#pragma once

#include <string>
#include <vector>

#include "Model.h"
#include "Simulation.h"

/**
 * @file AutoTuner.h
 * @brief Автоматический подбор коэффициентов ПИД-регулятора по критериям
 *        качества переходного процесса.
 */

/// Критерий (профиль весов) автоматической настройки.
enum class TuningCriterion {
    Balanced,  ///< Компромисс: быстродействие + точность + умеренное перерегулирование.
    Fast,      ///< Приоритет минимального времени переходного процесса.
    Accurate,  ///< Приоритет минимальной ошибки и IAE.
    Smooth     ///< Приоритет минимального перерегулирования.
};

/// Параметры автоматической настройки и симуляции при переборе.
struct TuningConfig {
    double dt = 1.0;                    ///< Шаг квантования ПИД и объекта.
    double uMin = -100.0;               ///< Нижняя граница управления.
    double uMax = 100.0;                ///< Верхняя граница управления.
    int horizon = 200;                  ///< Горизонт моделирования одного варианта.
    double epsilon = 0.05;              ///< Допуск @f$|e|\le\varepsilon@f$ для метрик.
    TuningCriterion criterion = TuningCriterion::Balanced;  ///< Профиль качества.
};

/// Лучший результат одного этапа последовательного подбора.
struct TuningStage {
    std::string stage;       ///< Название этапа (например, "P: Kp").
    std::string parameter;   ///< Имя настраиваемого параметра (Kp/Ki/Kd).
    double value = 0.0;      ///< Выбранное значение параметра.
    double kp = 0.0;         ///< Коэффициент Kp после этапа.
    double ki = 0.0;         ///< Коэффициент Ki после этапа.
    double kd = 0.0;         ///< Коэффициент Kd после этапа.
    QualityMetrics metrics;  ///< Показатели качества лучшего варианта.
    double cost = 0.0;       ///< Значение критериальной функции.
};

/// Один проверенный кандидат (для трассировки/CSV).
struct TuningCandidate {
    int stageIndex = 0;      ///< Номер этапа (0..4).
    std::string stage;       ///< Название этапа.
    double kp = 0.0;         ///< Проверяемый Kp.
    double ki = 0.0;         ///< Проверяемый Ki.
    double kd = 0.0;         ///< Проверяемый Kd.
    double value = 0.0;      ///< Значение варьируемого параметра.
    QualityMetrics metrics;  ///< Метрики кандидата.
    double cost = 0.0;       ///< Критериальная функция.
    bool bestInStage = false;  ///< Лучший ли вариант на этапе.
};

/// Полный результат автоматической настройки.
struct TuningResult {
    double kp = 0.0;                   ///< Подобранный Kp.
    double ki = 0.0;                   ///< Подобранный Ki.
    double kd = 0.0;                   ///< Подобранный Kd.
    QualityMetrics metrics;            ///< Метрики лучшего варианта.
    double bestCost = 0.0;             ///< Минимальное значение критерия.
    TuningCriterion criterion = TuningCriterion::Balanced;  ///< Использованный критерий.
    std::vector<TuningStage> stages;   ///< Лучшие варианты по этапам.
    std::vector<TuningCandidate> candidates;  ///< Полная трассировка перебора.
    int evaluations = 0;               ///< Число выполненных симуляций.
};

/**
 * @brief Автоматический подбор @f$K_p, K_i, K_d@f$ методом последовательного
 *        подбора (покоординатного спуска) по критерию качества.
 *
 * На каждом этапе перебирается сетка значений одного коэффициента при
 * фиксированных остальных; выбирается вариант с минимальной критериальной
 * функцией
 * @f[
 *   J = w_{IAE}\,\mathrm{IAE} + w_t\,t_\text{пп}
 *     + w_e\,|e_N| + w_\sigma \max(0,\sigma-\sigma_{\max}) + 1000\,[\,\text{не сошлось}\,].
 * @f]
 * Этапы:
 *   1. P-регулятор: перебор @f$K_p@f$ при @f$K_i=K_d=0@f$;
 *   2. PI-регулятор: перебор @f$K_i@f$;
 *   3. уточнение @f$K_p@f$ при найденном @f$K_i@f$;
 *   4. уточнение @f$K_i@f$;
 *   5. PID-регулятор: перебор @f$K_d@f$.
 *
 * Все симуляции детерминированы, поэтому результат воспроизводим.
 */
class AutoTuner {
public:
    /// Просчитать один вариант коэффициентов и вернуть метрики качества.
    static QualityMetrics evaluate(Model& plant, double kp, double ki, double kd,
                                   double setpoint, const TuningConfig& config);

    /// Значение критериальной функции для метрик и профиля критерия.
    static double cost(const QualityMetrics& metrics, TuningCriterion criterion);

    /// Выполнить полный последовательный подбор коэффициентов.
    static TuningResult tune(Model& plant, double setpoint,
                             const TuningConfig& config);

    /// Имя критерия для CSV/консоли: Balanced, Fast, Accurate, Smooth.
    static std::string criterionName(TuningCriterion criterion);
};
