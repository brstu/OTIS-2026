#pragma once
#include <complex>
#include <iosfwd>

namespace otis14 {
enum class Status { stable, marginal, unstable };

struct Stability {
    std::complex<double> z1;
    std::complex<double> z2;
    Status status;
    bool isStable() const { return status == Status::stable; }
};

Stability analyze(double a1, double a2);
void printStability(std::ostream& out, const Stability& result);
}
