/** @file Plant.cpp
 * @brief Уравнения объектов и выбор модели.
 */
#include "Plant.h"
#include <stdexcept>

namespace pid14 {
double Linear::step(double u) {
    const double current = value();
    const double next = 0.6 * current - 0.15 * previous + 0.4 * u;
    previous = current;
    setValue(next);
    return next;
}

double Relay::step(double u) {
    const double current = value();
    const bool positive = u > 0.2 || (u >= -0.2 && current > 0);
    setValue(0.75 * current + (positive ? 0.5 : -0.5));
    return value();
}

double Decay::step(double) {
    const double current = value();
    setValue(current - period(Kind::decay) * 0.15 * current);
    return value();
}

std::unique_ptr<Plant> makePlant(Kind kind) {
    switch (kind) {
    case Kind::linear: return std::make_unique<Linear>();
    case Kind::relay: return std::make_unique<Relay>();
    case Kind::decay: return std::make_unique<Decay>();
    }
    throw std::invalid_argument("Choose model 1, 2 or 3");
}

double period(Kind kind) {
    return kind == Kind::decay ? 0.5 : 1.0;
}

const char* label(Kind kind) {
    switch (kind) {
    case Kind::linear: return "1.3";
    case Kind::relay: return "2.7";
    case Kind::decay: return "3.1";
    }
    throw std::invalid_argument("Unknown model");
}
}
