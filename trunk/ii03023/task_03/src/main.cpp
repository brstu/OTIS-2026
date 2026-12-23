/**
 * @file main.cpp
 * @brief interactive console application for pid temperature control (variant 16).
 */

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif
#include "plant_models.hpp"
#include "regulator.hpp"
#include "runner.hpp"

using namespace std;

static double promptScalar(const string& label, double def_val) {
    cout << label << " [Enter = " << def_val << "]: ";
    string raw;
    if (getline(cin, raw) && !raw.empty()) {
        stringstream ss(raw);
        double v = 0.0;
        if (ss >> v) {
            return v;
        }
    }
    return def_val;
}

static int promptInteger(const string& label, int def_val, int min_v, int max_v) {
    cout << label << " [Enter = " << def_val << "]: ";
    string raw;
    if (getline(cin, raw) && !raw.empty()) {
        stringstream ss(raw);
        int v = def_val;
        if (ss >> v && v >= min_v && v <= max_v) {
            return v;
        }
    }
    return def_val;
}

static bool promptFlag(const string& label, bool def_val) {
    cout << label << " [1-да / 0-нет, Enter = " << (def_val ? "1" : "0") << "]: ";
    string raw;
    if (getline(cin, raw) && !raw.empty()) {
        if (raw == "1" || raw == "y" || raw == "Y") {
            return true;
        }
        if (raw == "0" || raw == "n" || raw == "N") {
            return false;
        }
    }
    return def_val;
}

static string locatePlotScript(const char* exe_arg) {
    const char* paths[3] = {"plot_results.py", "..\\plot_results.py", "..\\..\\plot_results.py"};
    for (int i = 0; i < 3; ++i) {
        ifstream f(paths[i]);
        if (f.good()) {
            return paths[i];
        }
    }
    if (exe_arg != nullptr) {
        string full = exe_arg;
        size_t slash = full.find_last_of("\\/");
        if (slash != string::npos) {
            string candidate = full.substr(0, slash + 1) + "..\\..\\plot_results.py";
            ifstream f(candidate);
            if (f.good()) {
                return candidate;
            }
        }
    }
    return "plot_results.py";
}

/**
 * @brief application entry point.
 * @param argc cli argument count.
 * @param argv cli argument values.
 * @return exit status code.
 */
int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    int plant_idx = 1;
    int stop_idx = 1;
    bool quiet = false;
    bool do_graph = false;

    PlantParams params = {0.5, 0.2, 0.1, 0.4, 0.1, 0.0};
    PIDGains gains = {0.8, 0.35, 0.05, 1.0};
    ActuatorBounds bounds = {-100.0, 100.0, true};
    RunSettings settings = {StopRule::BY_COUNT, 50, 0.01, 20.0, 1.0};
    string csv_out = "pid_results.csv";

    bool has_a1 = false;
    bool has_b = false;
    bool has_mdt = false;

    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--quiet") {
            quiet = true;
        } else if (arg == "--graph") {
            do_graph = true;
        } else if (arg == "--plant" && i + 1 < argc) {
            plant_idx = stoi(argv[++i]);
        } else if (arg == "--a1" && i + 1 < argc) {
            params.a1 = stod(argv[++i]);
            has_a1 = true;
        } else if (arg == "--a2" && i + 1 < argc) {
            params.a2 = stod(argv[++i]);
        } else if (arg == "--a3" && i + 1 < argc) {
            params.a3 = stod(argv[++i]);
        } else if (arg == "--b" && i + 1 < argc) {
            params.b = stod(argv[++i]);
            has_b = true;
        } else if (arg == "--mdt" && i + 1 < argc) {
            params.step_dt = stod(argv[++i]);
            has_mdt = true;
        } else if (arg == "--y0" && i + 1 < argc) {
            params.init_temp = stod(argv[++i]);
        } else if (arg == "--stop-mode" && i + 1 < argc) {
            stop_idx = stoi(argv[++i]);
        } else if (arg == "--limit" && i + 1 < argc) {
            settings.max_iters = stoi(argv[++i]);
        } else if (arg == "--tol" && i + 1 < argc) {
            settings.tol = stod(argv[++i]);
        } else if (arg == "--target" && i + 1 < argc) {
            settings.target = stod(argv[++i]);
        } else if (arg == "--kp" && i + 1 < argc) {
            gains.kp = stod(argv[++i]);
        } else if (arg == "--ki" && i + 1 < argc) {
            gains.ki = stod(argv[++i]);
        } else if (arg == "--kd" && i + 1 < argc) {
            gains.kd = stod(argv[++i]);
        } else if (arg == "--dt" && i + 1 < argc) {
            gains.dt = stod(argv[++i]);
            settings.dt = gains.dt;
        } else if (arg == "--umin" && i + 1 < argc) {
            bounds.low = stod(argv[++i]);
        } else if (arg == "--umax" && i + 1 < argc) {
            bounds.high = stod(argv[++i]);
        } else if (arg == "--aw" && i + 1 < argc) {
            bounds.anti_windup = (stoi(argv[++i]) != 0);
        } else if (arg == "--out" && i + 1 < argc) {
            csv_out = argv[++i];
        }
    }

    if (!quiet) {
        cout << "OTIS-2026 | Лабораторная работа №3 (Вариант 16)\n";
        cout << "Регулирование температуры дискретным ПИД-регулятором\n\n";

        cout << "Шаг 1. Выбор объекта управления из ЛР №1:\n"
             << "  1 - Model 1.6  (линейная 3-го порядка: y[k+1] = a1*y[k]+a2*y[k-1]+a3*y[k-2]+b*u)\n"
             << "  2 - Model 2.10 (нелинейная: y[k+1] = a*y[k] + b*tanh(u))\n"
             << "  3 - Model 3.4  (дифф. уравнение: dy/dt = -a*y^2)\n";
        plant_idx = promptInteger("Выберите модель (1-3)", 1, 1, 3);

        if (plant_idx == 2) {
            params.a1 = 0.7;
            params.b = 0.6;
            settings.target = 1.2;
            gains = {1.1, 0.45, 0.05, 1.0};
        } else if (plant_idx == 3) {
            params.a1 = 0.01;
            params.step_dt = 0.1;
            settings.target = 15.0;
            gains = {0.45, 0.25, 0.02, 1.0};
        }

        cout << "\nШаг 2. Параметры модели и температура:\n";
        if (plant_idx == 1) {
            params.a1 = promptScalar("  a1", params.a1);
            params.a2 = promptScalar("  a2", params.a2);
            params.a3 = promptScalar("  a3", params.a3);
            params.b = promptScalar("  b", params.b);
        } else if (plant_idx == 2) {
            params.a1 = promptScalar("  a", params.a1);
            params.b = promptScalar("  b", params.b);
        } else {
            params.a1 = promptScalar("  a (коэффициент распада)", params.a1);
            params.step_dt = promptScalar("  dt_мод (шаг интегрирования)", params.step_dt);
        }
        params.init_temp = promptScalar("  Начальная температура y0", params.init_temp);
        settings.target = promptScalar("  Заданная температура (уставка)", settings.target);

        cout << "\nШаг 3. Параметры ПИД-регулятора:\n";
        gains.kp = promptScalar("  Kp", gains.kp);
        gains.ki = promptScalar("  Ki", gains.ki);
        gains.kd = promptScalar("  Kd", gains.kd);
        gains.dt = promptScalar("  Шаг дискретизации dt", gains.dt);
        settings.dt = gains.dt;
        bounds.low = promptScalar("  Минимум управления u_min", bounds.low);
        bounds.high = promptScalar("  Максимум управления u_max", bounds.high);
        bounds.anti_windup = promptFlag("  Защита от насыщения (Anti-windup)", bounds.anti_windup);

        cout << "\nШаг 4. Режим моделирования:\n"
             << "  1 - Режим А (фиксированное количество шагов)\n"
             << "  2 - Режим Б (до достижения точности |e| <= tol)\n";
        stop_idx = promptInteger("Выберите режим (1-2)", 1, 1, 2);
        if (stop_idx == 1) {
            settings.max_iters = promptInteger("  Количество шагов", settings.max_iters, 1, 10000);
        } else {
            settings.tol = promptScalar("  Допустимая ошибка tol", settings.tol);
            settings.max_iters = promptInteger("  Предельное число шагов", 500, 1, 10000);
        }
        do_graph = true;
    } else {
        if (plant_idx == 2) {
            if (!has_a1) { params.a1 = 0.7; }
            if (!has_b) { params.b = 0.6; }
        } else if (plant_idx == 3) {
            if (!has_a1) { params.a1 = 0.01; }
            if (!has_mdt) { params.step_dt = 0.1; }
        }
    }

    PlantKind kind = PlantKind::LINEAR_1_6;
    if (plant_idx == 2) {
        kind = PlantKind::NONLINEAR_2_10;
    } else if (plant_idx == 3) {
        kind = PlantKind::DECAY_3_4;
    }

    settings.rule = (stop_idx == 2) ? StopRule::BY_TOLERANCE : StopRule::BY_COUNT;

    PlantBase* plant = buildPlant(kind, params);
    DiscretePID pid(gains, bounds);

    ControlLoopRunner::renderSummary(settings, plant, pid, params);
    TrajectoryData data = ControlLoopRunner::execute(plant, pid, settings);
    ControlLoopRunner::renderTable(data, plant->title());

    if (settings.rule == StopRule::BY_TOLERANCE) {
        cout << "Установившийся режим: " << (data.settled ? "ДОСТИГНУТ" : "НЕ ДОСТИГНУТ")
             << " (шагов: " << data.length << ")\n";
    }

    if (ControlLoopRunner::writeCsv(data, csv_out, plant->title())) {
        cout << "CSV сохранён: " << csv_out << "\n";
    } else {
        cerr << "Ошибка записи CSV: " << csv_out << "\n";
    }

    if (do_graph) {
        string script = locatePlotScript(argc > 0 ? argv[0] : nullptr);
        cout << "Построение графика...\n";
        string cmd = "py -3 \"" + script + "\" --csv \"" + csv_out + "\"";
        if (!quiet) {
            cmd += " --show";
        }
        int rc = system(cmd.c_str());
        if (rc != 0) {
            cerr << "Не удалось построить график (код " << rc << ")\n";
        }
    }

    ControlLoopRunner::release(data);
    delete plant;

    if (!quiet) {
        cout << "\nНажмите Enter для завершения...";
        string dummy;
        getline(cin, dummy);
    }

    return 0;
}
