#include "Model.h"
#include <cmath>

Model::Model(double aVal, double bVal, double hVal)
    : a(aVal), b(bVal), h(hVal) {}

Model11::Model11(double aVal, double bVal)
    : Model(aVal, bVal, 0.0) {}

double Model11::calculate(double y, double u) {
    return getA() * y + getB() * u;
}

Model25::Model25(double aVal, double bVal)
    : Model(aVal, bVal, 0.0) {}

double Model25::calculate(double y, double u) {
    double sign = 0.0;
    if (u > 0.0) {
        sign = 1.0;
    } else if (u < 0.0) {
        sign = -1.0;
    }

    return getA() * y + getB() * sign * (1.0 - std::exp(-std::fabs(u)));
}

Model39::Model39(double bVal, double hVal)
    : Model(0.0, bVal, hVal) {}

double Model39::calculate(double y, double u) {
    return y + getH() * getB() * std::tanh(u);
}
