#ifndef OTIS_II02902_TASK02_STABILITY_ANALYZER_H
#define OTIS_II02902_TASK02_STABILITY_ANALYZER_H

#include <cstddef>
#include <ostream>

struct StabilityReport {
    double dominantPole;
    std::size_t delayMultiplicity;
    bool isAsymptoticallyStable;
    bool isOnBoundary;
};

class StabilityAnalyzer {
public:
    static constexpr double kTolerance = 1e-12;

    [[nodiscard]] static StabilityReport evaluate(double coeffA, std::size_t delaySteps);
    [[nodiscard]] static bool isStable(double coeffA);
    static bool verifyAndWarn(double coeffA, std::size_t delaySteps, std::ostream& output);
};

#endif // OTIS_II02902_TASK02_STABILITY_ANALYZER_H