#ifndef STABILITY_ANALYZER_H
#define STABILITY_ANALYZER_H

#include <complex>
#include <ostream>
#include <vector>

class StabilityAnalyzer {
private:
    double a1;
    double a2;
    double a3;

public:
    StabilityAnalyzer(double a1_val, double a2_val, double a3_val);

    std::vector<std::complex<double>> getCharacteristicRoots() const;
    bool isStable() const;
    bool checkAndWarn(std::ostream& out) const;
};

#endif // STABILITY_ANALYZER_H