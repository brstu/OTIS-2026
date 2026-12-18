#pragma once
#include <string>

enum class SignalKind {
    StepSignal,
    ImpulseSignal,
    HarmonicSignal
};

class PlantModel {
public:
    PlantModel(double coeffA, std::string label)
        : mainCoeff_(coeffA), title_(std::move(label)) {}

    virtual ~PlantModel() = default;

    virtual double advance(double uNow, double uPrev1, double uPrev2) = 0;
    virtual void clearState() = 0;

    const std::string& title() const { return title_; }
    double primaryA() const { return mainCoeff_; }

protected:
    double readA() const { return mainCoeff_; }

private:
    double mainCoeff_;
    std::string title_;
};