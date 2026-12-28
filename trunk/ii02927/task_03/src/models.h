#pragma once

/**
 * @file models.h
 * @brief Controlled plants (discrete models) for Lab 3.
 */

#include <cmath>
#include <memory>
#include <string>
#include <iostream>

 /**
  * @class Plant
  * @brief Abstract base for controlled plants.
  */
class Plant {
public:
    virtual ~Plant() = default;
    virtual double step(double u) = 0;
    virtual void reset() = 0;
    virtual std::string name() const = 0;
};

/**
 * @class PlantLinear
 * @brief Third-order linear discrete plant (Model 1.6).
 */
class PlantLinear : public Plant {
    double p1;
    double p2;
    double p3;
    double gain;
    double x = 0.0;
    double x1 = 0.0;
    double x2 = 0.0;

public:
    PlantLinear(double p1_, double p2_, double p3_, double gain_)
        : p1(p1_), p2(p2_), p3(p3_), gain(gain_) {
    }

    double step(double u) override {
        const double next = p1 * x + p2 * x1 + p3 * x2 + gain * u;
        x2 = x1;
        x1 = x;
        x = next;
        return x;
    }

    void reset() override {
        x = 0.0;
        x1 = 0.0;
        x2 = 0.0;
    }

    std::string name() const override {
        return "Linear Plant (Model 1.6)";
    }
};

/**
 * @class PlantNonlinear
 * @brief Chaotic logistic map (Model 2.8).
 */
class PlantNonlinear : public Plant {
    double alpha;
    double beta;
    double gamma;
    double x = 0.0;
    double prev = 0.0;

public:
    PlantNonlinear(double alpha_, double beta_, double gamma_)
        : alpha(alpha_), beta(beta_), gamma(gamma_) {
    }

    double step(double u) override {
        const double next = alpha * x * (1.0 - x)
            + beta * u
            + gamma * std::sin(prev * u);
        prev = x;
        x = next;
        return x;
    }

    void reset() override {
        x = 0.0;
        prev = 0.0;
    }

    std::string name() const override {
        return "Nonlinear Plant (Model 2.8)";
    }
};

/**
 * @class PlantDiff
 * @brief Euler-integrated differential equation (Model 3.10).
 */
class PlantDiff : public Plant {
    double decay;
    double offset;
    double dt;
    double x = 0.0;

public:
    PlantDiff(double decay_, double offset_, double dt_)
        : decay(decay_), offset(offset_), dt(dt_) {
    }

    double step(double u) override {
        x = x + dt * (-decay * x + offset + u);
        return x;
    }

    void reset() override {
        x = 0.0;
    }

    std::string name() const override {
        return "Differential Plant (Model 3.10)";
    }
};