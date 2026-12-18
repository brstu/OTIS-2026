#pragma once
#include "StabilityAnalyzer.h"

class AutoregressiveModel {
public:
    AutoregressiveModel(double alpha1, double alpha2, double beta1, double beta2)
        : alpha1_(alpha1), alpha2_(alpha2), beta1_(beta1), beta2_(beta2) {
        StabilityCheck::warnIfUnstable(alpha1_, alpha2_);
    }

    void reinit(double initY = 0.0, double prevY = 0.0) {
        yLag1_ = initY;
        yLag2_ = prevY;
        uLag1_ = 0.0;
    }

    double advance(double inputVal) {
        const double nextState = alpha1_ * yLag1_ + alpha2_ * yLag2_
                               + beta1_ * inputVal + beta2_ * uLag1_;
        yLag2_ = yLag1_;
        yLag1_ = nextState;
        uLag1_ = inputVal;
        return nextState;
    }

private:
    double alpha1_;
    double alpha2_;
    double beta1_;
    double beta2_;
    double yLag1_ = 0.0;
    double yLag2_ = 0.0;
    double uLag1_ = 0.0;
};