#include "StabilityAnalyzer.h"
#include <cmath>

bool isStable(double z)
{
    return std::fabs(z) < 1.0;
}

double pole11(double a) { return a; }
double pole25(double a) { return a; }
double pole39() { return 1.0; }

bool warnIfUnstable(const std::string& modelName, double z, std::ostream& out)
{
    if (isStable(z))
        return false;

    out << "WARNING: model " << modelName << " is not stable (|z| = "
        << std::fabs(z) << " >= 1)\n";
    return true;
}