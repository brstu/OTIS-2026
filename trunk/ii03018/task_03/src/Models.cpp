/**
 * @file Models.cpp
 * @brief Реализация математических моделей.
 */

#include "Models.h"
#include <cmath>
#include <iostream>

Model1_7::Model1_7(double aVal, double b1Val, double b2Val, double b3Val)
    : a(aVal), b1(b1Val), b2(b2Val), b3(b3Val) {
    checkStability(a);
}

bool Model1_7::checkStability(double aCoeff) {
    if (std::abs(aCoeff) >= 1.0) {
        std::cout << "Model 1.7 is unstable: |a| = "
            << std::abs(aCoeff) << " >= 1.0 \n";
        return false;
    }
    return true;
}

bool Model1_7::isStable() const {
    return checkStability(a);
}

double Model1_7::nextStep(double u) {
    const double yNext = a * y + b1 * u + b2 * uPrev1 + b3 * uPrev2;
    uPrev2 = uPrev1;
    uPrev1 = u;
    y = yNext;
    return y;
}

void Model1_7::reset() {
    y = 0.0;
    uPrev1 = 0.0;
    uPrev2 = 0.0;
}

Model2_9::Model2_9(double aVal, double bVal)
    : a(aVal), b(bVal) {}

double Model2_9::nextStep(double u) {
    double signU = 0.0;
    if (u > 0.0) {
        signU = 1.0;
    }
    else if (u < 0.0) {
        signU = -1.0;
    }
    y = a * y + b * std::sqrt(std::abs(u)) * signU;
    return y;
}

void Model2_9::reset() {
    y = 0.0;
}

Model3_1::Model3_1(double aVal, double dtVal, double bVal)
    : a(aVal), dt(dtVal), b(bVal) {}

double Model3_1::nextStep(double u) {
    y = y + dt * (-a * y + b * u);
    return y;
}

void Model3_1::reset() {
    y = 0.0;
}