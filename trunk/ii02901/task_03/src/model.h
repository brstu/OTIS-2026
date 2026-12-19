#pragma once

// Реализация моделей для задания 03.
class IModel {
public:
    virtual ~IModel() = default;

    virtual double step(double previous_state, double control_input) const = 0;
};

class LinearStateUpdate final : public IModel {
private:
    double state_multiplier_;
    double control_multiplier_;

public:
    LinearStateUpdate(double state_multiplier, double control_multiplier);

    double step(double previous_state, double control_input) const override;
};

class DeadZoneStateUpdate final : public IModel {
private:
    double state_multiplier_;
    double control_multiplier_;
    double limit_;

    static double apply_limit(double value, double limit);

public:
    DeadZoneStateUpdate(double state_multiplier, double control_multiplier, double limit);

    double step(double previous_state, double control_input) const override;
};

class SinusoidalStateUpdate final : public IModel {
private:
    double control_multiplier_;
    double time_delta_;

public:
    SinusoidalStateUpdate(double control_multiplier, double time_delta);

    double step(double previous_state, double control_input) const override;
};

// Совместимость со старыми именами.
using model = IModel;
using model1_1 = LinearStateUpdate;
using model2_3 = DeadZoneStateUpdate;
using model3_5 = SinusoidalStateUpdate;