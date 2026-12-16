/**
 * @file main.cpp
 * @brief Точка входа: ПИД-регулирование температуры, выбор объекта и режима симуляции.
 */
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "cli.hpp"
#include "interactive.hpp"
#include "plot.hpp"
#include "simulation.hpp"

namespace {

/// Выполнить одну симуляцию и вывести результаты. @return код возврата
int runOnce(const pidlab::CliOptions& opts) {
    using namespace pidlab;
    auto plant = makePlant(opts.plant, opts.sim.dt, opts.plantOv);
    PidController pid(opts.pid);

    std::cout << "--------------------------------------------------\n"
              << "Plant: " << plant->name() << "\n"
              << "Setpoint w = " << opts.sim.setpoint << ", initial y0 = " << opts.sim.y0 << "\n"
              << "PID: Kp = " << opts.pid.kp << ", Ki = " << opts.pid.ki << ", Kd = " << opts.pid.kd
              << ", dt = " << opts.pid.dt << ", u in [" << opts.pid.uMin << ", " << opts.pid.uMax << "]\n"
              << "--------------------------------------------------\n";

    const SimResult res = runSimulation(*plant, pid, opts.sim);
    if (!opts.quiet) std::cout << formatTable(res, opts.tableStep);

    const Metrics m = computeMetrics(res, opts.sim.setpoint);
    std::cout << "\nOvershoot: " << m.overshootPercent << " %, settling time: " << m.settlingTime
              << " s, final |e|: " << m.steadyStateError << ", max u: " << m.maxControl << "\n";
    if (opts.sim.mode == SimMode::UntilSettled)
        std::cout << (res.settled ? "Mode B: tolerance reached after " + std::to_string(res.rows.size()) +
                                        " steps.\n"
                                  : "Mode B: tolerance NOT reached (step limit).\n");

    if (!opts.csvPath.empty()) {
        if (!writeCsv(res, opts.csvPath)) {
            std::cerr << "Error: cannot write " << opts.csvPath << "\n";
            return 2;
        }
        std::cout << "CSV saved: " << opts.csvPath << "\n";
    }

    if (!opts.noPlot) {
        std::ostringstream titleStream;
        titleStream << "PID: " << plant->name()
                    << ", w = " << opts.sim.setpoint
                    << ", y0 = " << opts.sim.y0
                    << ", Kp = " << opts.pid.kp
                    << ", Ki = " << opts.pid.ki
                    << ", Kd = " << opts.pid.kd;
        if (!writePlotHtml(res, titleStream.str(), opts.plotPath)) {
            std::cerr << "Error: cannot write " << opts.plotPath << "\n";
            return 3;
        }
        std::cout << "Chart saved: " << opts.plotPath << "\n";
        if (!opts.noOpen) openInBrowser(opts.plotPath);
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    using namespace pidlab;
    std::vector<std::string> args(argv + 1, argv + argc);
    CliOptions opts;
    if (std::string error; !parseArgs(args, opts, error)) {
        std::cerr << "Error: " << error << "\n" << usageText();
        return 1;
    }
    if (opts.help) {
        std::cout << usageText();
        return 0;
    }

    if (!opts.interactive) return runOnce(opts);

    // Диалоговый режим: можно запускать симуляции повторно, окно не закрывается сразу.
    int code = 0;
    do {
        if (!runInteractiveSetup(std::cin, std::cout, opts)) return code;
        code = runOnce(opts);
        std::cout << "\n";
    } while (askYesNo(std::cin, std::cout, "Run another simulation?", false));

    std::cout << "\nPress Enter to exit...";
    std::string dummy;
    std::getline(std::cin, dummy);
    return code;
}
