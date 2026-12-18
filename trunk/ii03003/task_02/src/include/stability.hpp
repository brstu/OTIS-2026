#pragma once

struct LinearStability {
    double root;
    bool asymptoticallyStable;
};

// Analyzes the free response y[k+1] = a*y[k].
LinearStability analyzeLinearStability(double a);

