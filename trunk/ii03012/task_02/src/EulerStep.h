#pragma once

#include <cmath>

inline bool validEulerStep(double dt)
{
    return std::isfinite(dt) && dt > 0.0;
}
