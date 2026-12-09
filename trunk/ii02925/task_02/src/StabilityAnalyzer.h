#pragma once

#include <complex>
#include <ostream>
#include <utility>

class StabilityAnalyzer {
public:
    static std::pair<std::complex<double>, std::complex<double>> computeRoots(double a1, double a2);
    static bool isStable(double a1, double a2);
    static bool checkAndWarn(double a1, double a2, std::ostream& out);
};