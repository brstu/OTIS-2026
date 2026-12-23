/**
 * @file runner.cpp
 * @brief implementation of closed-loop simulation runner and utf-8 table renderer.
 */

#include "runner.hpp"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;

static size_t countUtf8Chars(const string& s) {
    size_t cnt = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char byte = static_cast<unsigned char>(s[i]);
        if ((byte & 0xC0) != 0x80) {
            ++cnt;
        }
    }
    return cnt;
}

static string toFixedStr(double val) {
    ostringstream oss;
    oss << fixed << setprecision(4) << val;
    return oss.str();
}

void ControlLoopRunner::renderSummary(const RunSettings& settings,
                                      const PlantBase* plant,
                                      const DiscretePID& pid,
                                      const PlantParams& params) {
    string name = (plant != nullptr) ? plant->title() : "Unknown";
    PIDGains g = pid.gains();
    ActuatorBounds b = pid.bounds();

    cout << "\n=== КОНФИГУРАЦИЯ ЗАПУСКА ===\n";
    cout << fixed << setprecision(4);
    cout << "  Модель объекта    : " << name << "\n";
    if (name == "Model 1.6") {
        cout << "  Коэффициенты      : a1=" << params.a1 << ", a2=" << params.a2
             << ", a3=" << params.a3 << ", b=" << params.b << ", y0=" << params.init_temp << "\n";
    } else if (name == "Model 2.10") {
        cout << "  Коэффициенты      : a=" << params.a1 << ", b=" << params.b
             << ", y0=" << params.init_temp << "\n";
    } else {
        cout << "  Коэффициенты      : a=" << params.a1 << ", dt_мод=" << params.step_dt
             << ", y0=" << params.init_temp << "\n";
    }
    cout << "  Режим остановки   : "
         << (settings.rule == StopRule::BY_TOLERANCE
             ? "Режим Б (по точности |e| <= tol)"
             : "Режим А (фиксированное число шагов)") << "\n";
    if (settings.rule == StopRule::BY_TOLERANCE) {
        cout << "  Допуск tol        : " << settings.tol << " (лимит шагов: " << settings.max_iters << ")\n";
    } else {
        cout << "  Число шагов       : " << settings.max_iters << "\n";
    }
    cout << "  Уставка           : " << settings.target << "\n";
    cout << "  ПИД-коэффициенты  : Kp=" << g.kp << ", Ki=" << g.ki << ", Kd=" << g.kd << ", dt=" << g.dt << "\n";
    cout << "  Границы сигнала   : [" << b.low << ", " << b.high << "]\n";
    cout << "  Anti-windup       : " << (b.anti_windup ? "ВКЛЮЧЁН" : "ОТКЛЮЧЁН") << "\n";
    cout << "============================\n";
}

TrajectoryData ControlLoopRunner::execute(PlantBase* plant, DiscretePID& pid, const RunSettings& settings) {
    TrajectoryData data;
    data.rows = nullptr;
    data.length = 0;
    data.settled = false;

    if (plant == nullptr || settings.max_iters <= 0) {
        return data;
    }

    int limit = settings.max_iters;
    double step_dt = settings.dt > 0.0 ? settings.dt : 1.0;
    double tol = settings.tol >= 0.0 ? settings.tol : 0.01;

    data.rows = new TrajectoryRow[limit];

    for (int k = 0; k < limit; ++k) {
        double y_cur = plant->currentOutput();
        double u = pid.update(settings.target, y_cur);
        double y_next = plant->advance(u);
        double err_next = settings.target - y_next;

        TrajectoryRow row;
        row.idx = k;
        row.t = k * step_dt;
        row.target = settings.target;
        row.temp = y_next;
        row.ctrl = u;
        row.err = err_next;

        data.rows[data.length] = row;
        data.length++;

        if (settings.rule == StopRule::BY_TOLERANCE && fabs(err_next) <= tol) {
            data.settled = true;
            break;
        }
    }

    return data;
}

void ControlLoopRunner::release(TrajectoryData& data) {
    if (data.rows != nullptr) {
        delete[] data.rows;
        data.rows = nullptr;
    }
    data.length = 0;
    data.settled = false;
}

void ControlLoopRunner::renderTable(const TrajectoryData& data, const string& plant_name) {
    const int ncols = 6;
    const string titles[6] = {
        "Шаг", "Время", "Задание", "Температура", "Управление", "Ошибка"
    };

    size_t* col_w = new size_t[ncols];
    for (int c = 0; c < ncols; ++c) {
        col_w[c] = countUtf8Chars(titles[c]);
    }

    string* grid = new string[data.length * ncols];
    for (int r = 0; r < data.length; ++r) {
        const TrajectoryRow& row = data.rows[r];
        int offset = r * ncols;
        grid[offset + 0] = to_string(row.idx);
        grid[offset + 1] = toFixedStr(row.t);
        grid[offset + 2] = toFixedStr(row.target);
        grid[offset + 3] = toFixedStr(row.temp);
        grid[offset + 4] = toFixedStr(row.ctrl);
        grid[offset + 5] = toFixedStr(row.err);

        for (int c = 0; c < ncols; ++c) {
            size_t w = countUtf8Chars(grid[offset + c]);
            if (w > col_w[c]) {
                col_w[c] = w;
            }
        }
    }

    cout << "\nТаблица переходного процесса (" << plant_name << "):\n";

    auto drawLine = [&]() {
        cout << "+";
        for (int c = 0; c < ncols; ++c) {
            cout << string(col_w[c] + 2, '-') << "+";
        }
        cout << "\n";
    };

    auto drawRow = [&](const string* row_vals, bool header) {
        cout << "|";
        for (int c = 0; c < ncols; ++c) {
            size_t vis = countUtf8Chars(row_vals[c]);
            size_t spaces = col_w[c] - vis;
            cout << " ";
            if (header || c == 0) {
                cout << row_vals[c] << string(spaces, ' ');
            } else {
                cout << string(spaces, ' ') << row_vals[c];
            }
            cout << " |";
        }
        cout << "\n";
    };

    drawLine();
    drawRow(titles, true);
    drawLine();
    for (int r = 0; r < data.length; ++r) {
        drawRow(&grid[r * ncols], false);
    }
    drawLine();

    delete[] grid;
    delete[] col_w;
}

bool ControlLoopRunner::writeCsv(const TrajectoryData& data, const string& file_path, const string& plant_name) {
    ofstream file(file_path);
    if (!file.is_open()) {
        return false;
    }

    file << "step,time,setpoint,temperature,control,error,model_name\n";
    file << fixed << setprecision(6);
    for (int i = 0; i < data.length; ++i) {
        const TrajectoryRow& row = data.rows[i];
        file << row.idx << ","
             << row.t << ","
             << row.target << ","
             << row.temp << ","
             << row.ctrl << ","
             << row.err << ","
             << plant_name << "\n";
    }
    file.close();
    return true;
}
