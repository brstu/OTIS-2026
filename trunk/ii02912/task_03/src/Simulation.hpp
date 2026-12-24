/**
 * @file Simulation.hpp
 * @brief Замкнутая система «ПИД-регулятор + объект» и два режима симуляции.
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <ostream>
#include <string>
#include <vector>

#include "Model.hpp"
#include "PidController.hpp"

/** @brief Одна строка таблицы результатов. */
struct Sample {
    int tau = 0;        ///< Номер такта τ.
    double w = 0.0;     ///< Заданное значение w.
    double y = 0.0;     ///< Выход объекта y(τ).
    double e = 0.0;     ///< Ошибка e(τ) = w − y(τ).
    double u = 0.0;     ///< Управляющее воздействие u(τ).
};

/** @brief Режим симуляции. */
enum class SimMode {
    FixedSteps,   ///< Режим А: ровно n шагов.
    UntilSettled  ///< Режим Б: пока |e| не станет ≤ ε.
};

/** @brief Параметры симуляции. */
struct SimConfig {
    SimMode mode = SimMode::FixedSteps;
    int n = 50;              ///< Режим А: число шагов (строки τ = 0..n).
    double u0 = 0.0;         ///< Начальное управление регулятора u(-1).
    double eps = 0.05;       ///< Режим Б: допустимая ошибка ε.
    int hold = 1;            ///< Режим Б: сколько тактов подряд |e| ≤ ε.
    int maxSteps = 10000;    ///< Режим Б: защитный предел числа шагов.
};

/** @brief Результат симуляции. */
struct SimResult {
    std::vector<Sample> samples;  ///< Таблица τ, w, y, e, u.
    bool settled = false;         ///< Достигнут ли установившийся режим (режим Б).
    int settleStep = -1;          ///< Такт, на котором условие |e| ≤ ε выполнилось.
};

/** @brief Показатели качества переходного процесса. */
struct Metrics {
    double overshootPct = 0.0;   ///< Перерегулирование, %.
    double steadyError = 0.0;    ///< Установившаяся ошибка (по последней точке).
    int settlingTime = -1;       ///< Время регулирования (вход в зону ±band навсегда), такты.
    double peak = 0.0;           ///< Максимум y.
};

/**
 * @brief Выполнить симуляцию замкнутой системы.
 *
 * На каждом такте: e(τ) = w − y(τ); u(τ) = PID(e); y(τ+1) = Plant(u(τ)).
 *
 * @param model Объект управления (будет сброшен).
 * @param pid   Регулятор (будет сброшен).
 * @param w     Заданное значение.
 * @param cfg   Режим и параметры симуляции.
 * @return Таблица результатов.
 */
inline SimResult simulate(Model& model, PidController& pid, double w, const SimConfig& cfg) {
    model.reset();
    pid.reset(cfg.u0);

    SimResult res;
    int inBand = 0;
    const int limit = (cfg.mode == SimMode::FixedSteps) ? cfg.n : cfg.maxSteps;

    for (int tau = 0; tau <= limit; ++tau) {
        Sample s;
        s.tau = tau;
        s.w = w;
        s.y = model.y();
        s.e = w - s.y;
        s.u = pid.compute(s.e);
        res.samples.push_back(s);

        if (cfg.mode == SimMode::UntilSettled) {
            inBand = (std::fabs(s.e) <= cfg.eps) ? inBand + 1 : 0;
            if (inBand >= std::max(1, cfg.hold)) {
                res.settled = true;
                res.settleStep = tau;
                break;
            }
        }
        model.nextStep(s.u);
    }
    return res;
}

/**
 * @brief Посчитать показатели качества.
 * @param r    Результат симуляции.
 * @param band Относительная зона установления (по умолчанию 2 % от w).
 */
inline Metrics computeMetrics(const SimResult& r, double band = 0.02) {
    Metrics m;
    if (r.samples.empty()) return m;
    const double w = r.samples.front().w;
    for (const auto& s : r.samples) m.peak = std::max(m.peak, s.y);
    if (w != 0.0) m.overshootPct = std::max(0.0, (m.peak - w) / std::fabs(w) * 100.0);
    m.steadyError = r.samples.back().e;

    const double tol = band * std::fabs(w);
    m.settlingTime = -1;
    for (int i = static_cast<int>(r.samples.size()) - 1; i >= 0; --i) {
        if (std::fabs(r.samples[static_cast<size_t>(i)].e) > tol) {
            if (i + 1 < static_cast<int>(r.samples.size())) {
                m.settlingTime = r.samples[static_cast<size_t>(i + 1)].tau;
            }
            return m;
        }
    }
    m.settlingTime = r.samples.front().tau;
    return m;
}

/** @brief Вывести таблицу результатов в поток в строгом табличном виде. */
inline void printTable(std::ostream& os, const SimResult& r) {
    os << std::setw(6) << "tau" << std::setw(12) << "w" << std::setw(14) << "y"
       << std::setw(14) << "e" << std::setw(14) << "u" << '\n';
    os << std::string(60, '-') << '\n' << std::fixed << std::setprecision(4);
    for (const auto& s : r.samples) {
        os << std::setw(6) << s.tau << std::setw(12) << s.w << std::setw(14) << s.y
           << std::setw(14) << s.e << std::setw(14) << s.u << '\n';
    }
}

/** @brief Записать результаты в CSV (tau,w,y,e,u). @return true при успехе. */
inline bool writeCsv(const std::string& path, const SimResult& r) {
    std::ofstream f(path);
    if (!f) return false;
    f << "tau,w,y,e,u\n" << std::fixed << std::setprecision(6);
    for (const auto& s : r.samples) {
        f << s.tau << ',' << s.w << ',' << s.y << ',' << s.e << ',' << s.u << '\n';
    }
    return static_cast<bool>(f);
}
