#include "Plant.h"

#include <cmath>
#include <stdexcept>
#include <utility>

#include "Model1_10.h"
#include "Model2_2.h"
#include "Model3_4.h"

ModelPlant::ModelPlant(std::unique_ptr<Model> model, double dt,
                       double initialOutput, double inputGain)
    : model_(std::move(model)),
      dt_(dt),
      initialOutput_(initialOutput),
      inputGain_(inputGain),
      output_(initialOutput) {
    if (!model_) {
        throw std::invalid_argument("Plant model must not be null.");
    }
    if (!std::isfinite(dt_) || dt_ <= 0.0) {
        throw std::invalid_argument("Sampling period dt must be positive and finite.");
    }
    if (!std::isfinite(initialOutput_) || !std::isfinite(inputGain_)) {
        throw std::invalid_argument("Initial output and input gain must be finite.");
    }
}

double ModelPlant::output() const { return output_; }

double ModelPlant::step(double u) {
    if (!std::isfinite(u)) {
        throw std::invalid_argument("Control input must be a finite number.");
    }

    output_ = model_->next(output_, u, previousInputDelay_, dt_) + inputGain_ * u;
    previousInputDelay_ = previousInput_;
    previousInput_ = u;
    return output_;
}

void ModelPlant::reset() {
    output_ = initialOutput_;
    previousInput_ = 0.0;
    previousInputDelay_ = 0.0;
}

std::string ModelPlant::name() const { return model_->name(); }

std::unique_ptr<IPlant> makeLinearPlant(double a1, double b1, double b2,
                                        double dt, double initialOutput) {
    return std::make_unique<ModelPlant>(std::make_unique<Model1_10>(a1, b1, b2),
                                        dt, initialOutput, 0.0);
}

std::unique_ptr<IPlant> makeSaturationPlant(double a, double b, double uMin, double uMax,
                                            double dt, double initialOutput) {
    return std::make_unique<ModelPlant>(std::make_unique<Model2_2>(a, b, uMin, uMax),
                                        dt, initialOutput, 0.0);
}

std::unique_ptr<IPlant> makeDifferentialPlant(double a, double dt, double initialOutput) {
    return std::make_unique<ModelPlant>(std::make_unique<Model3_4>(a),
                                        dt, initialOutput, dt);
}
