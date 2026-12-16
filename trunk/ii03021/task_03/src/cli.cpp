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
    double v = 0;
    if (!toDouble(s, v) || v < 0) return false;
    out = static_cast<std::size_t>(v);
    return true;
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
    bool kpSet = false, kiSet = false, kdSet = false;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        if (a == "--help" || a == "-h") { o.help = true; continue; }
        if (a == "--quiet") { o.quiet = true; continue; }
        if (a == "--no-plot") { o.noPlot = true; continue; }
        if (a == "--no-open") { o.noOpen = true; continue; }

        if (i + 1 >= args.size()) { error = "missing value for " + a; return false; }
        const std::string& v = args[++i];
        double d = 0;

        if (a == "--plant") {
            if (!parsePlantType(v, o.plant)) { error = "unknown plant: " + v; return false; }
        } else if (a == "--mode") {
            if (v == "A" || v == "a") o.sim.mode = SimMode::FixedSteps;
            else if (v == "B" || v == "b") o.sim.mode = SimMode::UntilSettled;
            else { error = "unknown mode: " + v; return false; }
        } else if (a == "--n") {
            if (!toSize(v, o.sim.steps)) { error = "bad value for --n"; return false; }
        } else if (a == "--table-step") {
            if (!toSize(v, o.tableStep) || o.tableStep < 1) { error = "bad value for --table-step"; return false; }
        } else if (a == "--plot") {
            o.plotPath = v;
        } else if (a == "--csv") {
            o.csvPath = v;
        } else {
            if (!toDouble(v, d)) { error = "bad numeric value for " + a; return false; }
            if (a == "--eps") o.sim.epsilon = d;
            else if (a == "--sp") o.sim.setpoint = d;
            else if (a == "--y0") o.sim.y0 = d;
            else if (a == "--a") o.plantOv.a = d;
            else if (a == "--b") o.plantOv.b = d;
            else if (a == "--delay") {
                if (d < 1) { error = "--delay must be >= 1"; return false; }
                o.plantOv.delay = static_cast<int>(d);
            }
            else if (a == "--kp") { o.pid.kp = d; kpSet = true; }
            else if (a == "--ki") { o.pid.ki = d; kiSet = true; }
            else if (a == "--kd") { o.pid.kd = d; kdSet = true; }
            else if (a == "--dt") {
                if (d <= 0) { error = "--dt must be positive"; return false; }
                o.pid.dt = d;
                o.sim.dt = d;
            }
            else if (a == "--umin") o.pid.uMin = d;
            else if (a == "--umax") o.pid.uMax = d;
            else { error = "unknown option: " + a; return false; }
        }
    }
    const PidParams g = defaultGains(o.plant);
    if (!kpSet) o.pid.kp = g.kp;
    if (!kiSet) o.pid.ki = g.ki;
    if (!kdSet) o.pid.kd = g.kd;
    if (o.pid.uMin > o.pid.uMax) { error = "umin must be <= umax"; return false; }
    return true;
}

}  // namespace pidlab
