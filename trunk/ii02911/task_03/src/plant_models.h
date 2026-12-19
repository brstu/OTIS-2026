#pragma once

#include <string>

class ControlledPlant {
public:
    virtual ~ControlledPlant() = default;

    double step(double u, double dt);
    void reset();

    double output() const noexcept {
        return y_;
    }

    virtual std::string name() const = 0;

protected:
    virtual double computeNext(double u, double dt) const = 0;

    double previousOutput() const noexcept {
        return yPrev_;
    }

    double previousPreviousOutput() const noexcept {
        return yPrev2_;
    }

private:
    double y_{0.0};
    double yPrev_{0.0};
    double yPrev2_{0.0};
};

class PlantModel1_9 final : public ControlledPlant {
public:
    PlantModel1_9(double a1, double a2, double a3, double b1) noexcept;

    std::string name() const override {
        return "Model 1.9 (Variant 30)";
    }

protected:
    double computeNext(double u, double dt) const override;

private:
    double a1_;
    double a2_;
    double a3_;
    double b1_;
};

class PlantModel2_6 final : public ControlledPlant {
public:
    PlantModel2_6(double a1, double a2, double b) noexcept;

    std::string name() const override {
        return "Model 2.6 (Variant 30)";
    }

protected:
    double computeNext(double u, double dt) const override;

private:
    double a1_;
    double a2_;
    double b_;
};

class PlantModel3_9 final : public ControlledPlant {
public:
    explicit PlantModel3_9(double b) noexcept;

    std::string name() const override {
        return "Model 3.9 (Variant 30)";
    }

protected:
    double computeNext(double u, double dt) const override;

private:
    double b_;
};
