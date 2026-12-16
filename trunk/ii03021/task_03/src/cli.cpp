#include "cli.hpp"

#include <cstdlib>

namespace pidlab {

namespace {

bool toDouble(const std::string& s, double& out) {
    char* end = nullptr;
    out = std::strtod(s.c_str(), &end);
    return end != s.c_str() && *end == '\0';
}

bool toSize(const std::string& s, std::size_t& out) {
    double v = 0.0;
    if (!toDouble(s, v) || v < 0.0) return false;
    out = static_cast<std::size_t>(v);
    return true;
}

struct GainFlags {
    bool kp = false;
    bool ki = false;
    bool kd = false;
};

bool applyNumericOption(const std::string& opt, const std::string& val, CliOptions& o, GainFlags& set,
                        std::string& error) {
    double d = 0.0;
    if (!toDouble(val, d)) {
        error = "bad numeric value for " + opt;
        return false;
    }
    if (opt == "--eps") { o.sim.epsilon = d; return true; }
    if (opt == "--sp") { o.sim.setpoint = d; return true; }
    if (opt == "--y0") { o.sim.y0 = d; return true; }
    if (opt == "--a") { o.plantOv.a = d; return true; }
    if (opt == "--b") { o.plantOv.b = d; return true; }
    if (opt == "--delay") {
        if (d < 1.0) { error = "--delay must be >= 1"; return false; }
        o.plantOv.delay = static_cast<int>(d);
        return true;
    }
    if (opt == "--kp") { o.pid.kp = d; set.kp = true; return true; }
    if (opt == "--ki") { o.pid.ki = d; set.ki = true; return true; }
    if (opt == "--kd") { o.pid.kd = d; set.kd = true; return true; }
    if (opt == "--dt") {
        if (d <= 0.0) { error = "--dt must be positive"; return false; }
        o.pid.dt = d;
        o.sim.dt = d;
        return true;
    }
    if (opt == "--umin") { o.pid.uMin = d; return true; }
    if (opt == "--umax") { o.pid.uMax = d; return true; }

    error = "unknown option: " + opt;
    return false;
}

bool applyValueOption(const std::string& opt, const std::string& val, CliOptions& o, GainFlags& set,
                      std::string& error) {
    if (opt == "--plant") {
        if (!parsePlantType(val, o.plant)) { error = "unknown plant: " + val; return false; }
        return true;
    }
    if (opt == "--mode") {
        if (val == "A" || val == "a") { o.sim.mode = SimMode::FixedSteps; return true; }
        if (val == "B" || val == "b") { o.sim.mode = SimMode::UntilSettled; return true; }
        error = "unknown mode: " + val;
        return false;
    }
    if (opt == "--n") {
        if (!toSize(val, o.sim.steps)) { error = "bad value for --n"; return false; }
        return true;
    }
    if (opt == "--table-step") {
        if (!toSize(val, o.tableStep) || o.tableStep < 1) { error = "bad value for --table-step"; return false; }
        return true;
    }
    if (opt == "--plot") { o.plotPath = val; return true; }
    if (opt == "--csv") { o.csvPath = val; return true; }

    return applyNumericOption(opt, val, o, set, error);
}

}  // namespace

PidParams defaultGains(PlantType type) {
    PidParams p;
    switch (type) {
        case PlantType::Linear: p.kp = 1.5; p.ki = 0.15; p.kd = 3.0; break;
        case PlantType::Nonlinear: p.kp = 0.1; p.ki = 0.2; p.kd = 0.0; break;
        case PlantType::Ode: p.kp = 1.0; p.ki = 0.05; p.kd = 0.2; break;
    }
    return p;
}

std::string usageText() {
    return "Usage: pid_sim [options]\n"
           "  --plant linear|nonlinear|ode   plant model (default linear)\n"
           "  --mode A|B                     A: fixed n steps, B: until |e|<=eps (default A)\n"
           "  --n N                          steps for mode A (default 100)\n"
           "  --eps E                        tolerance for mode B (default 0.01)\n"
           "  --sp W                         setpoint temperature (default 20)\n"
           "  --a A / --b B                  plant coefficients a, b (variant 2, lab 1)\n"
           "  --delay K                      control delay k >= 1 (linear model 1.2)\n"
           "  --y0 Y                         initial temperature (default 0)\n"
           "  --kp/--ki/--kd V               PID gains (default: tuned values for the chosen plant)\n"
           "  --table-step N                 print every N-th row of the table (default 1)\n"
           "  --dt T                         sampling step, s (default 1)\n"
           "  --umin/--umax V                actuator limits (default 0..100)\n"
           "  --csv FILE                     export table to CSV\n"
           "  --plot FILE                    save chart as HTML (default plot.html, opens in browser)\n"
           "  --no-plot                      do not build the chart\n"
           "  --no-open                      build the chart but do not open the browser\n"
           "  --quiet                        do not print table\n"
           "  --help                         show this help\n"
           "Run without arguments for interactive mode.\n";
}

bool parseArgs(const std::vector<std::string>& args, CliOptions& o, std::string& error) {
    if (args.empty()) {
        o.interactive = true;
        return true;
    }
    GainFlags set;
    std::size_t i = 0;
    while (i < args.size()) {
        const std::string& a = args[i];
        if (a == "--help" || a == "-h") { o.help = true; ++i; continue; }
        if (a == "--quiet") { o.quiet = true; ++i; continue; }
        if (a == "--no-plot") { o.noPlot = true; ++i; continue; }
        if (a == "--no-open") { o.noOpen = true; ++i; continue; }

        if (i + 1 >= args.size()) {
            error = "missing value for " + a;
            return false;
        }
        if (!applyValueOption(a, args[i + 1], o, set, error)) return false;
        i += 2;
    }
    const PidParams g = defaultGains(o.plant);
    if (!set.kp) o.pid.kp = g.kp;
    if (!set.ki) o.pid.ki = g.ki;
    if (!set.kd) o.pid.kd = g.kd;
    if (o.pid.uMin > o.pid.uMax) {
        error = "umin must be <= umax";
        return false;
    }
    return true;
}

}  // namespace pidlab
