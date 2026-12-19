#include "Stability.h"
#include <algorithm>
#include <cmath>
#include <ostream>
#include <stdexcept>

namespace otis14 {
Stability analyze(double a1, double a2) {
    if (!std::isfinite(a1) || !std::isfinite(a2)) {
        throw std::invalid_argument("Non-finite coefficient");
    }
    // Solve z^2 - a1*z - a2 = 0. Scale before squaring large numbers.
    const double half = a1 / 2;
    const double scale = std::max(std::abs(half), std::sqrt(std::abs(a2)));
    if (scale == 0) {
        return {0., 0., Status::stable};
    }
    const double h = half / scale;
    const double d = h * h + (a2 / scale) / scale;
    const double offset = scale * std::sqrt(std::abs(d));
    std::complex<double> first;
    std::complex<double> second;
    if (d < 0) {
        first = {half, offset};
        second = std::conj(first);
    } else {
        // Vieta's product avoids cancellation for the smaller root.
        first = half + std::copysign(offset, half);
        second = -a2 / first.real();
    }

    // Jury inequalities avoid a decision based on rounded complex roots.
    const double sum = std::abs(a1) + a2;
    Status status = Status::unstable;
    if (a2 > -1 && sum < 1) {
        status = Status::stable;
    } else if (a2 >= -1 && sum <= 1 && std::abs(a1) < 2) {
        status = Status::marginal;
    }
    return {first, second, status};
}

void printStability(std::ostream& out, const Stability& result) {
    out << "Roots (Re,Im): (" << result.z1.real() << ',' << result.z1.imag()
        << ") and (" << result.z2.real() << ',' << result.z2.imag() << ')'
        << "\nModuli: " << std::abs(result.z1) << " and " << std::abs(result.z2) << '\n';
    if (result.isStable()) {
        out << "Asymptotically stable.\n";
    } else if (result.status == Status::marginal) {
        out << "WARNING: unit circle boundary. Free response may not decay.\n";
    } else {
        out << "WARNING: unstable system. The response may diverge.\n";
    }
}
}
