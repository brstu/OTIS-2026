#include "PidController.h"

#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

/**
 * @file main.cpp
 * @brief Точка входа для моделирования САУ с дискретным ПИД-регулятором (ЛР №3).
 */

namespace {

enum class PlantType {
  Model1_4 = 1,
  Model2_8 = 2,
  Model3_2 = 3
};

struct SimulationRow {
  int step = 0;
  double time = 0.0;
  double setpoint = 0.0;
  double error = 0.0;
  double control = 0.0;
  double output = 0.0;
};

struct PlantState {
  double y = 0.0;
  double y_prev = 0.0;
  double u_prev1 = 0.0;
  double u_prev2 = 0.0;

  void reset() {
    y = 0.0;
    y_prev = 0.0;
    u_prev1 = 0.0;
    u_prev2 = 0.0;
  }
};

/**
 * @brief Выполняет один шаг выбранного объекта управления (Model1_4, Model2_8, Model3_2).
 */
double stepPlant(PlantType plant, PlantState& state, double u, double dt) {
  double next_y = state.y;

  switch (plant) {
    case PlantType::Model1_4: {
      // Линейная дискретная модель объекта управления
      next_y = 0.5 * state.y + 0.4 * u + 0.2 * state.u_prev1 + 0.1 * state.u_prev2;
      break;
    }
    case PlantType::Model2_8: {
      // Нелинейная модель объекта управления
      double nonlinear_u = std::sqrt(std::abs(u)) * ((u >= 0.0) ? 1.0 : -1.0);
      next_y = 0.6 * state.y + 0.5 * nonlinear_u + 0.1 * state.y_prev;
      break;
    }
    case PlantType::Model3_2:
    default: {
      // Инерционное звено / дифференциальное уравнение первого порядка с шагом dt
      const double tau = 1.0;
      const double k_plant = 1.0;
      next_y = state.y + (dt / tau) * (-state.y + k_plant * u);
      break;
    }
  }

  state.u_prev2 = state.u_prev1;
  state.u_prev1 = u;
  state.y_prev = state.y;
  state.y = next_y;
  return state.y;
}

int readInt(const std::string& prompt, int min_val, int max_val, int default_val) {
  while (true) {
    std::cout << prompt << " [" << min_val << ".." << max_val
              << ", по умолч. " << default_val << "]: ";
    std::string line;
    if (!std::getline(std::cin, line)) {
      return default_val;
    }
    if (line.empty()) {
      return default_val;
    }
    try {
      size_t idx = 0;
      int val = std::stoi(line, &idx);
      if (idx == line.size() && val >= min_val && val <= max_val) {
        return val;
      }
    } catch (...) {
      // Некорректный ввод — повторяем запрос
    }
    std::cout << "Ошибка ввода. Введите целое число в диапазоне ["
              << min_val << "; " << max_val << "].\n";
  }
}

double readDouble(const std::string& prompt, double default_val, bool must_be_positive = false) {
  while (true) {
    std::cout << prompt << " [по умолч. " << default_val << "]: ";
    std::string line;
    if (!std::getline(std::cin, line)) {
      return default_val;
    }
    if (line.empty()) {
      return default_val;
    }
    try {
      size_t idx = 0;
      double val = std::stod(line, &idx);
      if (idx == line.size() && std::isfinite(val)) {
        if (!must_be_positive || val > 0.0) {
          return val;
        }
      }
    } catch (...) {
      // Некорректный ввод — повторяем запрос
    }
    std::cout << (must_be_positive
                      ? "Ошибка ввода. Введите положительное конечное число.\n"
                      : "Ошибка ввода. Введите корректное число.\n");
  }
}

void printTable(const std::vector<SimulationRow>& rows) {
  std::cout << "\n";
  std::cout << std::setw(6)  << "Step"
            << std::setw(10) << "Time(s)"
            << std::setw(12) << "Target(w)"
            << std::setw(12) << "Output(y)"
            << std::setw(12) << "Control(u)"
            << std::setw(12) << "Error(e)" << "\n";
  std::cout << "------------------------------------------------------------------------\n";

  std::cout << std::fixed;
  for (const auto& r : rows) {
    std::cout << std::setw(6)  << r.step
              << std::setw(10) << std::setprecision(2) << r.time
              << std::setw(12) << std::setprecision(4) << r.output
              << std::setw(12) << std::setprecision(4) << r.setpoint
              << std::setw(12) << std::setprecision(4) << r.control
              << std::setw(12) << std::setprecision(4) << r.error << "\n";
  }
}

bool saveCsv(const std::string& path, const std::vector<SimulationRow>& rows) {
  std::ofstream out(path, std::ios::out | std::ios::trunc);
  if (!out.is_open()) {
    return false;
  }
  out << "step;time;w;y;u;e\n";
  out << std::fixed << std::setprecision(6);
  for (const auto& r : rows) {
    out << r.step << ";"
        << r.time << ";"
        << r.setpoint << ";"
        << r.output << ";"
        << r.control << ";"
        << r.error << "\n";
  }
  return out.good();
}

} // namespace

int main() {
  std::cout << "========================================\n";
  std::cout << " Моделирование САУ с ПИД-регулятором (ЛР 3)\n";
  std::cout << " Студент: ii02917\n";
  std::cout << "========================================\n\n";

  std::cout << "--- ШАГ 1: ВЫБОР ОБЪЕКТА УПРАВЛЕНИЯ ---\n";
  std::cout << "[1] Model1_4 (Линейная дискретная модель)\n";
  std::cout << "[2] Model2_8 (Нелинейная модель)\n";
  std::cout << "[3] Model3_2 (Модель первого порядка / интегратор)\n";
  int model_choice = readInt("Ваш выбор", 1, 3, 3);
  PlantType plant = static_cast<PlantType>(model_choice);

  std::cout << "\n--- ШАГ 2: КОЭФФИЦИЕНТЫ ПИД-РЕГУЛЯТОРА ---\n";
  double kp = readDouble("Kp (Пропорциональный)", 2.4);
  double ki = readDouble("Ki (Интегральный)", 1.6);
  double kd = readDouble("Kd (Дифференциальный)", 0.15);
  double dt = readDouble("dt (Шаг квантования по времени)", 0.1, true);
  double u_min = readDouble("u_min (Мин. выход актуатора)", -100.0);
  double u_max = readDouble("u_max (Макс. выход актуатора)", 100.0);

  if (u_min > u_max) {
    std::cout << "[WARN] u_min > u_max — значения поменяны местами.\n";
    std::swap(u_min, u_max);
  }

  std::cout << "\n--- ШАГ 3: РЕЖИМ СИМУЛЯЦИИ ---\n";
  std::cout << "[1] Режим А: Фиксированное число шагов (n)\n";
  std::cout << "[2] Режим Б: До достижения |e| <= epsilon\n";
  int mode = readInt("Ваш выбор", 1, 2, 1);

  std::cout << "\n--- ШАГ 4: ПАРАМЕТРЫ СИМУЛЯЦИИ ---\n";
  double setpoint = readDouble("Уставка w (желаемое значение)", 50.0);

  int fixed_steps = 120;
  double epsilon = 0.05;
  int max_steps = 10000;

  if (mode == 1) {
    fixed_steps = readInt("Количество шагов n", 1, 100000, 120);
  } else {
    epsilon = readDouble("Допустимая точность epsilon", 0.05, true);
    max_steps = readInt("Предельное число шагов", 1, 100000, 10000);
  }

  std::cout << "Путь для сохранения CSV (Enter — не сохранять): ";
  std::string csv_path;
  std::getline(std::cin, csv_path);

  PlantState plant_state;
  plant_state.reset();

  PidController pid(kp, ki, kd, dt, u_min, u_max);
  pid.reset();

  std::vector<SimulationRow> history;
  const int limit = (mode == 1) ? fixed_steps : max_steps;
  history.reserve(static_cast<size_t>(std::min(limit, 100000)));

  bool reached_epsilon = false;

  for (int i = 0; i < limit; ++i) {
    double current_error = setpoint - plant_state.y;
    if (mode == 2 && i > 0 && std::abs(current_error) <= epsilon) {
      reached_epsilon = true;
      break;
    }

    double u = pid.compute(setpoint, plant_state.y);
    double y = stepPlant(plant, plant_state, u, dt);
    double err_after = setpoint - y;

    SimulationRow row;
    row.step = i;
    row.time = i * dt;
    row.setpoint = setpoint;
    row.error = err_after;
    row.control = u;
    row.output = y;
    history.push_back(row);

    if (mode == 2 && std::abs(err_after) <= epsilon) {
      reached_epsilon = true;
      break;
    }
  }

  printTable(history);

  if (mode == 2) {
    if (reached_epsilon) {
      std::cout << "\n[INFO] Режим Б: заданная точность |e| <= " << epsilon
                << " достигнута за " << history.size() << " шагов.\n";
    } else {
      std::cout << "\n[WARN] Режим Б: достигнут предел шагов (" << max_steps
                << "), точность |e| <= " << epsilon << " не достигнута.\n";
    }
  }

  if (!csv_path.empty()) {
    if (saveCsv(csv_path, history)) {
      std::cout << "[OK] Результаты сохранены в: " << csv_path << "\n";
    } else {
      std::cout << "[ERROR] Не удалось записать CSV-файл: " << csv_path << "\n";
    }
  }

  return 0;
}