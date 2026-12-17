/**
 * @file cli.hpp
 * @brief Разбор аргументов командной строки.
 */
#pragma once

#include <string>
#include <vector>

#include "pid.hpp"
#include "plant.hpp"
#include "simulation.hpp"

namespace pidlab {

/**
 * @brief Коэффициенты ПИД, подобранные в отчёте для данной модели.
 * @return Kp, Ki, Kd, dt = 1, ограничение актуатора 0…100
 */
PidParams defaultGains(PlantType type);

/// Параметры запуска программы.
struct CliOptions {
    PlantType plant = PlantType::Linear;
    SimConfig sim;
    PidParams pid;
    PlantOverrides plantOv;  ///< коэффициенты модели (--a, --b, --delay)
    std::string csvPath;     ///< если не пусто — сохранить таблицу в CSV
    std::string plotPath = "plot.html";  ///< куда сохранить график
    bool noPlot = false;     ///< не строить график
    bool noOpen = false;     ///< не открывать график в браузере
    std::size_t tableStep = 1;  ///< печатать каждую N-ю строку таблицы
    bool quiet = false;      ///< не печатать таблицу в консоль
    bool interactive = false;///< диалоговый режим (нет аргументов)
    bool help = false;
};

/**
 * @brief Разобрать аргументы.
 * @param args аргументы без имени программы
 * @param[out] opts результат
 * @param[out] error текст ошибки (если вернулось false)
 * @return true при успешном разборе
 */
bool parseArgs(const std::vector<std::string>& args, CliOptions& opts, std::string& error);

/// @return текст справки
std::string usageText();

}  // namespace pidlab
