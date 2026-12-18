#pragma once

#include "model.h"

// Дифференциальное уравнение для лабораторной работы №2.
class DiffEq3_9 : public Model {
public:
    DiffEq3_9(double b, double dt);
    double step(double input) override;
    void reset() override;
    std::string getName() const override { return "DiffEq 3.9"; }

private:
    double b_ = 0.0;
    double dt_ = 0.0;
    double output_ = 0.0;
};
