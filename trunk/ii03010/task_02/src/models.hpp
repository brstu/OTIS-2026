#pragma once

#include <cstddef>
#include <functional>
#include <iosfwd>
#include <vector>

namespace otis {

using InputSignal = std::function<double(std::size_t)>;

enum class SignalKind { constant = 1, impulse, harmonic };
InputSignal makeSignal(SignalKind kind, double amplitude = 1.0);

class Model {
public:
    virtual ~Model() = default;
    virtual double nextValue(double y, const std::vector<double>& inputs) const = 0;
};

class DelayedInputModel final : public Model {
public:
    DelayedInputModel(double a, double b, std::size_t delay);
    double nextValue(double y, const std::vector<double>& inputs) const override;

private:
    double a_;
    double b_;
    std::size_t delay_;
};

class RelayModel final : public Model {
public:
    RelayModel(double a, double b, double epsilon);
    double nextValue(double y, const std::vector<double>& inputs) const override;

private:
    double a_;
    double b_;
    double epsilon_;
};

class DifferentialModel final : public Model {
public:
    DifferentialModel(double b, double timeStep);
    double nextValue(double y, const std::vector<double>& inputs) const override;

private:
    double b_;
    double timeStep_;
};

struct SimulationRow {
    std::size_t step;
    double input;
    double before;
    double after;
};

std::vector<SimulationRow> simulate(
    const Model& model, const InputSignal& signal, double initial, std::size_t steps);

enum class Stability { stable, boundary, unstable };

struct StabilityResult {
    double root;
    Stability status;
};

StabilityResult analyzeStability(double a);
void printStability(std::ostream& output, const StabilityResult& result);

} // namespace otis
