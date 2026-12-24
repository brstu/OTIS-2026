
/**
 * @file main.cpp
 * @brief ЛР №3: моделирование замкнутой системы с ПИД-регулятором.
 */

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>

#include "Model.hpp"
#include "PidController.hpp"
#include "Simulation.hpp"

namespace fs = std::filesystem;

#ifndef PLOT_SCRIPT
#define PLOT_SCRIPT "src/plot.py"
#endif

namespace {

    using Options = std::map<std::string, std::string, std::less<>>;

    struct PidGains {
        double kp;
        double ki;
        double kd;
    };

    struct PidSettings {
        double w = 40.0;
        double kp = 0.0;
        double ki = 0.0;
        double kd = 0.0;
        double dt = 1.0;
        double umin = 0.0;
        double umax = 0.0;
    };

    bool parseDouble(std::string s, double& out) {
        for (char& c : s) {
            if (c == ',') {
                c = '.';
            }
        }

        char* end = nullptr;
        errno = 0;

        const double value = std::strtod(s.c_str(), &end);

        if (end == s.c_str() || *end != '\0' ||
            errno == ERANGE || !std::isfinite(value)) {
            return false;
        }

        out = value;
        return true;
    }

    std::string formatNumber(double value) {
        std::ostringstream os;
        os << value;
        return os.str();
    }

    std::string readLine(const std::string& prompt) {
        std::cout << prompt;

        std::string s;

        if (!std::getline(std::cin, s)) {
            std::cout << '\n';
            std::exit(0);
        }

        const auto begin = s.find_first_not_of(" \t\r\n");
        const auto end = s.find_last_not_of(" \t\r\n");

        if (begin == std::string::npos) {
            return "";
        }

        return s.substr(begin, end - begin + 1);
    }

    double readDouble(const std::string& name, double def) {
        while (true) {
            const std::string s =
                readLine("  " + name + " [" + formatNumber(def) + "]: ");

            if (s.empty()) {
                return def;
            }

            if (double value = 0.0; parseDouble(s, value)) {
                return value;
            }

            std::cout << "  Ошибка: введите конечное число.\n";
        }
    }

    int readInt(const std::string& name, int def, int lo, int hi) {
        while (true) {
            const std::string s =
                readLine("  " + name + " [" + std::to_string(def) + "]: ");

            if (s.empty()) {
                return def;
            }

            if (double value = 0.0;
                parseDouble(s, value) &&
                value == std::floor(value) &&
                value >= lo && value <= hi) {
                return static_cast<int>(value);
            }

            std::cout << "  Ошибка: введите целое число от "
                << lo << " до " << hi << ".\n";
        }
    }

    void printUsage() {
        std::cout
            << "Использование: pid_sim [параметры] (без параметров — меню)\n"
            << "  --model 1|2|3       номер объекта\n"
            << "  --mode A|B          A: фиксированное число шагов; B: до допуска\n"
            << "  --n N               число шагов (60)\n"
            << "  --eps E --hold H    допуск и число последовательных попаданий в зону\n"
            << "  --w W --y0 Y        задание и начальное значение выхода\n"
            << "  --u1 U --u2 U       начальные u(-1) и u(-2)\n"
            << "  --a1 A --b1 B --b2 C  коэффициенты модели 1\n"
            << "  --a A --b B         коэффициенты модели 2\n"
            << "  --a3 A --h H        коэффициенты модели 3\n"
            << "  --plant-umin X --plant-umax X  насыщение модели 2\n"
            << "  --kp X --ki X --kd X --dt X    коэффициенты ПИД-регулятора\n"
            << "  --umin X --umax X   ограничения выхода регулятора\n"
            << "  --csv FILE --png FILE  пути таблицы и изображения\n"
            << "  --quiet             не выводить таблицу\n"
            << "  --help              справка\n";
    }

    void report(const Model& model, const PidController& pid,
        double w, const SimConfig& cfg,
        const SimResult& result, bool quiet) {
        std::cout << "\n=== " << model.name()
            << " | y0 = " << model.y0()
            << " | w = " << w
            << " | Kp = " << pid.kp()
            << ", Ki = " << pid.ki()
            << ", Kd = " << pid.kd()
            << ", dt = " << pid.dt()
            << " | u in [" << pid.uMin()
            << ", " << pid.uMax() << "] ===\n";

        if (!quiet) {
            printTable(std::cout, result);
        }

        const Metrics metrics = computeMetrics(result);

        std::cout << std::fixed << std::setprecision(4)
            << "\nПоказатели: перерегулирование = "
            << metrics.overshootPct
            << " %, ошибка в конце = "
            << metrics.steadyError
            << ", время регулирования (±2 %) = ";

        if (metrics.settlingTime >= 0) {
            std::cout << metrics.settlingTime << " тактов\n";
        }
        else {
            std::cout << "не достигнуто\n";
        }

        if (cfg.mode == SimMode::UntilSettled) {
            if (result.settled) {
                std::cout << "Установившийся режим достигнут на такте "
                    << result.settleStep << ".\n";
            }
            else {
                std::cout << "Допуск не достигнут за "
                    << cfg.maxSteps << " тактов.\n";
            }
        }
    }

    bool buildPlot(const fs::path& csv, const fs::path& png, bool show) {
        std::string args = " \"" + std::string(PLOT_SCRIPT) + "\" single \""
            + csv.string() + "\" \"" + png.string() + "\"";

        if (show) {
            args += " --show";
        }

#ifdef _WIN32
        int rc = std::system(("python" + args).c_str());

        if (rc != 0) {
            rc = std::system(("py" + args).c_str());
        }
#else
        const int rc = std::system(("python3" + args).c_str());
#endif

        if (rc != 0) {
            std::cerr
                << "[!] Не удалось построить график. Установите Python и matplotlib: "
                << "python -m pip install matplotlib\n";
        }

        return rc == 0;
    }

    bool validPlant(const PlantParameters& p, int id) {
        switch (id) {
        case 1:
            return true;
        case 2:
            return p.modelUMin < p.modelUMax;
        case 3:
            return p.a >= 0.0 && p.h > 0.0;
        default:
            return false;
        }
    }

    PidGains defaultGains(int id) {
        switch (id) {
        case 1:
            return { 0.8, 0.2, 0.1 };
        case 2:
            return { 1.0, 0.4, 0.1 };
        case 3:
            return { 2.0, 0.1, 0.0 };
        default:
            return { 0.8, 0.2, 0.1 };
        }
    }

    bool parseOptions(int argc, char** argv, Options& options,
        bool& helpRequested) {
        int i = 1;
        helpRequested = false;

        while (i < argc) {
            const std::string argument = argv[i];

            if (argument == "--help" || argument == "-h") {
                printUsage();
                helpRequested = true;
                return false;
            }

            if (argument == "--quiet") {
                options[argument] = "1";
                ++i;
                continue;
            }

            if (argument.rfind("--", 0) != 0 || i + 1 >= argc) {
                std::cerr << "Неизвестный или неполный параметр: "
                    << argument << "\n";
                return false;
            }

            options[argument] = argv[i + 1];
            i += 2;
        }

        return true;
    }

    double optionDouble(const Options& options, const char* key,
        double def, bool& ok) {
        const auto it = options.find(key);

        if (it == options.end()) {
            return def;
        }

        double value = 0.0;

        if (!parseDouble(it->second, value)) {
            std::cerr << "Неверное число для " << key << "\n";
            ok = false;
            return def;
        }

        return value;
    }

    void readBatchPlantParameters(const Options& options,
        PlantParameters& parameters,
        bool& ok) {
        parameters.a1 = optionDouble(options, "--a1", parameters.a1, ok);
        parameters.b1 = optionDouble(options, "--b1", parameters.b1, ok);
        parameters.b2 = optionDouble(options, "--b2", parameters.b2, ok);

        parameters.a = optionDouble(options, "--a", parameters.a, ok);
        parameters.a3 = optionDouble(options, "--a3", parameters.a3, ok);
        parameters.b = optionDouble(options, "--b", parameters.b, ok);
        parameters.h = optionDouble(options, "--h", parameters.h, ok);

        parameters.y0 = optionDouble(options, "--y0", parameters.y0, ok);

        parameters.u1 = optionDouble(options, "--u1", parameters.u1, ok);
        parameters.u2 = optionDouble(options, "--u2", parameters.u2, ok);

        parameters.modelUMin = optionDouble(
            options, "--plant-umin", parameters.modelUMin, ok);
        parameters.modelUMax = optionDouble(
            options, "--plant-umax", parameters.modelUMax, ok);
    }

    bool readBatchSimulationConfig(const Options& options,
        SimConfig& cfg, bool& ok) {
        std::string mode = "A";
        const auto modeIt = options.find("--mode");

        if (modeIt != options.end()) {
            mode = modeIt->second;
        }

        if (mode != "A" && mode != "a" &&
            mode != "B" && mode != "b") {
            std::cerr << "--mode должен быть A или B.\n";
            return false;
        }

        cfg.mode = (mode == "B" || mode == "b")
            ? SimMode::UntilSettled
            : SimMode::FixedSteps;

        const double n = optionDouble(options, "--n", 60, ok);
        const double hold = optionDouble(options, "--hold", 1, ok);

        cfg.eps = optionDouble(options, "--eps", 0.05, ok);
        cfg.maxSteps = 10000;

        if (!ok) {
            return false;
        }

        if (n != std::floor(n) || n < 1 || n > 100000 ||
            hold != std::floor(hold) || hold < 1 || hold > 100000) {
            std::cerr << "Некорректные n или hold.\n";
            return false;
        }

        cfg.n = static_cast<int>(n);
        cfg.hold = static_cast<int>(hold);

        return true;
    }

    void readBatchPidSettings(const Options& options,
        const PlantConfig& plant, int id,
        PidSettings& settings, bool& ok) {
        const PidGains gains = defaultGains(id);

        settings.w = optionDouble(options, "--w", 40.0, ok);
        settings.kp = optionDouble(options, "--kp", gains.kp, ok);
        settings.ki = optionDouble(options, "--ki", gains.ki, ok);
        settings.kd = optionDouble(options, "--kd", gains.kd, ok);
        settings.dt = optionDouble(options, "--dt", 1.0, ok);
        settings.umin = optionDouble(options, "--umin", plant.uMin, ok);
        settings.umax = optionDouble(options, "--umax", plant.uMax, ok);
    }

    bool validateBatchParameters(const PlantParameters& parameters,
        int id, const SimConfig& cfg,
        const PidSettings& settings) {
        if (!validPlant(parameters, id) ||
            cfg.eps <= 0 ||
            settings.dt <= 0 ||
            settings.umin > settings.umax) {
            std::cerr
                << "Некорректные параметры модели, eps, dt или ограничения u.\n";
            return false;
        }

        return true;
    }

    fs::path optionPath(const Options& options, const char* key,
        const fs::path& defaultPath) {
        const auto it = options.find(key);

        if (it == options.end()) {
            return defaultPath;
        }

        return fs::path(it->second);
    }

    int runBatch(int argc, char** argv) {
        Options options;
        bool helpRequested = false;

        if (!parseOptions(argc, argv, options, helpRequested)) {
            return helpRequested ? 0 : 2;
        }

        bool ok = true;

        const double modelNumber = optionDouble(options, "--model", 1, ok);

        if (!ok) {
            return 2;
        }

        if (modelNumber != std::floor(modelNumber) ||
            modelNumber < 1 || modelNumber > 3) {
            std::cerr << "Модель должна быть 1, 2 или 3.\n";
            return 2;
        }

        const int id = static_cast<int>(modelNumber);

        PlantParameters parameters;
        readBatchPlantParameters(options, parameters, ok);

        SimConfig cfg;

        if (!readBatchSimulationConfig(options, cfg, ok) || !ok) {
            return 2;
        }

        cfg.u0 = parameters.u1;

        PlantConfig plant = makePlant(id, parameters);

        PidSettings settings;
        readBatchPidSettings(options, plant, id, settings, ok);

        if (!ok ||
            !validateBatchParameters(parameters, id, cfg, settings)) {
            return 2;
        }

        PidController pid(settings.kp, settings.ki, settings.kd,
            settings.dt, settings.umin, settings.umax);

        const SimResult result =
            simulate(*plant.model, pid, settings.w, cfg);

        report(*plant.model, pid, settings.w, cfg,
            result, options.count("--quiet") > 0);

        const fs::path defaultCsv =
            fs::path("results") / ("model" + std::to_string(id) + ".csv");

        const fs::path csv = optionPath(options, "--csv", defaultCsv);

        fs::path png = optionPath(options, "--png", csv);
        png.replace_extension(".png");

        if (csv.has_parent_path()) {
            fs::create_directories(csv.parent_path());
        }

        if (png.has_parent_path()) {
            fs::create_directories(png.parent_path());
        }

        if (!writeCsv(csv.string(), result)) {
            std::cerr << "Не удалось записать " << csv.string() << "\n";
            return 1;
        }

        std::cout << "Таблица сохранена: " << csv.string() << "\n";

        buildPlot(csv, png, false);

        return 0;
    }

    void readInteractivePlantParameters(int id,
        PlantParameters& parameters) {
        std::cout << "Параметры математической модели:\n";

        if (id == 1) {
            parameters.a1 = readDouble("a1", parameters.a1);
            parameters.b1 = readDouble("b1", parameters.b1);
            parameters.b2 = readDouble("b2", parameters.b2);
        }

        if (id == 2) {
            parameters.a = readDouble("a", parameters.a);
            parameters.b = readDouble("b", parameters.b);

            parameters.modelUMin = readDouble(
                "нижняя граница насыщения", parameters.modelUMin);
            parameters.modelUMax = readDouble(
                "верхняя граница насыщения", parameters.modelUMax);
        }

        if (id == 3) {
            parameters.a3 = readDouble("a", parameters.a3);
            parameters.h = readDouble("h", parameters.h);
        }

        std::cout << "Начальные значения сигналов:\n";

        parameters.y0 = readDouble("выход объекта y(0)", parameters.y0);
        parameters.u1 = readDouble("управление u(-1)", parameters.u1);

        if (id == 1) {
            parameters.u2 = readDouble("управление u(-2)", parameters.u2);
        }
    }

    bool readInteractiveSimulationConfig(SimConfig& cfg) {
        std::cout
            << "Режим симуляции:\n"
            << "  1 - фиксированное число шагов\n"
            << "  2 - до попадания ошибки в допуск\n";

        const int mode = readInt("Режим", 1, 1, 2);

        cfg.mode = mode == 1
            ? SimMode::FixedSteps
            : SimMode::UntilSettled;

        if (cfg.mode == SimMode::FixedSteps) {
            cfg.n = readInt("n", 100, 1, 100000);
            return true;
        }

        cfg.eps = readDouble("eps", 0.05);
        cfg.hold = readInt("число тактов в допуске", 5, 1, 100000);

        if (cfg.eps <= 0) {
            std::cout << "eps должен быть положительным.\n";
            return false;
        }

        return true;
    }

    bool readInteractivePidSettings(const PlantConfig& plant, int id,
        PidSettings& settings) {
        std::cout << "Параметры задания и ПИД-регулятора:\n";

        settings.w = readDouble("заданное значение w", 40.0);

        const PidGains gains = defaultGains(id);

        settings.kp = readDouble("Kp", gains.kp);
        settings.ki = readDouble("Ki", gains.ki);
        settings.kd = readDouble("Kd", gains.kd);

        settings.dt = readDouble("dt", 1.0);
        settings.umin = readDouble("Umin регулятора", plant.uMin);
        settings.umax = readDouble("Umax регулятора", plant.uMax);

        if (settings.dt <= 0 || settings.umin > settings.umax) {
            std::cout
                << "dt должен быть > 0, Umin не должен превышать Umax.\n";
            return false;
        }

        return true;
    }

    void saveInteractiveResult(const SimResult& result,
        const Model& model,
        const PidController& pid,
        double w, const SimConfig& cfg,
        int id, double y0) {
        report(model, pid, w, cfg, result, false);

        const std::string stem =
            "model" + std::to_string(id) +
            "_w" + formatNumber(w) +
            "_y0_" + formatNumber(y0);

        const fs::path csv = fs::path("results") / (stem + ".csv");
        const fs::path png = fs::path("results") / (stem + ".png");

        if (writeCsv(csv.string(), result)) {
            std::cout << "Таблица сохранена: " << csv.string() << "\n";

            if (buildPlot(csv, png, true)) {
                std::cout << "Изображение сохранено: "
                    << png.string() << "\n";
            }
        }
        else {
            std::cerr << "Не удалось сохранить CSV.\n";
        }
    }

    bool runInteractiveSession() {
        std::cout
            << "\nОбъект управления:\n"
            << "  1 - y(t+1)=a1*y(t)+b1*u(t)+b2*u(t-2)\n"
            << "  2 - y(t+1)=a*y(t)+b*sat(u(t))\n"
            << "  3 - dy/dt=-a*y^2+u (метод Эйлера)\n";

        const int id = readInt("Номер модели", 1, 1, 3);

        PlantParameters parameters;
        readInteractivePlantParameters(id, parameters);

        if (!validPlant(parameters, id)) {
            std::cout
                << "Ошибка параметров (для модели 2 Umin < Umax; "
                << "для модели 3 a >= 0 и h > 0). Повторите ввод.\n";
            return true;
        }

        PlantConfig plant = makePlant(id, parameters);

        SimConfig cfg;

        if (!readInteractiveSimulationConfig(cfg)) {
            return true;
        }

        cfg.u0 = parameters.u1;

        PidSettings settings;

        if (!readInteractivePidSettings(plant, id, settings)) {
            return true;
        }

        PidController pid(settings.kp, settings.ki, settings.kd,
            settings.dt, settings.umin, settings.umax);

        const SimResult result =
            simulate(*plant.model, pid, settings.w, cfg);

        saveInteractiveResult(result, *plant.model, pid,
            settings.w, cfg, id, parameters.y0);

        const std::string again =
            readLine("\nЗапустить ещё раз? (y/n) [n]: ");

        return again == "y" || again == "Y";
    }

    int runInteractive() {
        std::cout
            << "Лабораторная работа №3. ПИД-регулятор (вариант 10)\n"
            << "Пустой ввод означает значение по умолчанию.\n";

        fs::create_directories("results");

        while (runInteractiveSession()) {
        }

        return 0;
    }

} // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    std::system("chcp 65001 >nul");   // русский текст в консоли Windows
#endif
    return argc > 1 ? runBatch(argc, argv) : runInteractive();
}
