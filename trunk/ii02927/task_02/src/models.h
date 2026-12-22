#pragma once
#include <cmath>
#include <memory>
#include <string>
#include <iostream>

// ======================= Базовый класс =======================
class DynamicModel {
public:
    virtual ~DynamicModel() = default;
    virtual double advance(double u) = 0;
    virtual void reset() = 0;
    virtual std::string describe() const = 0;
};

// ======================= Сигналы =======================
class InputSignal {
public:
    virtual ~InputSignal() = default;
    virtual double value(int tau) const = 0;
    virtual std::string name() const = 0;
};

class StepSignal : public InputSignal {
    double amplitude;
public:
    explicit StepSignal(double amp = 1.0) : amplitude(amp) {}
    double value(int) const override { return amplitude; }
    std::string name() const override { return "Step (u = const)"; }
};

class ImpulseSignal : public InputSignal {
public:
    double value(int tau) const override { return (tau == 1) ? 1.0 : 0.0; }
    std::string name() const override { return "Impulse (u_1 = 1, others 0)"; }
};

class HarmonicSignal : public InputSignal {
public:
    double value(int tau) const override { return std::sin(static_cast<double>(tau)); }
    std::string name() const override { return "Harmonic (u = sin(tau))"; }
};

// ======================= Model 1.6 =======================
class Model1_6 : public DynamicModel {
    double c1, c2, c3, gain;
    double state = 0.0;
    double prev1 = 0.0;
    double prev2 = 0.0;

public:
    Model1_6(double c1_, double c2_, double c3_, double gain_)
        : c1(c1_), c2(c2_), c3(c3_), gain(gain_) {
    }

    double advance(double u) override {
        double next = c1 * state + c2 * prev1 + c3 * prev2 + gain * u;
        prev2 = prev1;
        prev1 = state;
        state = next;
        return state;
    }

    void reset() override {
        state = 0.0;
        prev1 = 0.0;
        prev2 = 0.0;
    }

    std::string describe() const override {
        return "Model 1.6 (Third-Order System)";
    }
};

// ======================= Model 2.8 =======================
class Model2_8 : public DynamicModel {
    double alpha, beta, gamma;
    double state = 0.0;
    double prev = 0.0;

public:
    Model2_8(double alpha_, double beta_, double gamma_)
        : alpha(alpha_), beta(beta_), gamma(gamma_) {
    }

    double advance(double u) override {
        double next = alpha * state * (1.0 - state)
            + beta * u
            + gamma * std::sin(prev * u);
        prev = state;
        state = next;
        return state;
    }

    void reset() override {
        state = 0.0;
        prev = 0.0;
    }

    std::string describe() const override {
        return "Model 2.8 (Chaotic Logistic Map)";
    }
};

// ======================= Model 3.10 =======================
class Model3_10 : public DynamicModel {
    double decay, offset, step;
    double state = 0.0;

public:
    Model3_10(double decay_, double offset_, double step_)
        : decay(decay_), offset(offset_), step(step_) {
    }

    double advance(double u) override {
        state = state + step * (-decay * state + offset + u);
        return state;
    }

    void reset() override {
        state = 0.0;
    }

    std::string describe() const override {
        return "Model 3.10 (External Constant Offset)";
    }
};

// ======================= Фабрика моделей =======================
class ModelCreator {
public:
    static std::unique_ptr<DynamicModel> create(int choice) {
        switch (choice) {
        case 1: return createModel1_6();
        case 2: return createModel2_8();
        case 3: return createModel3_10();
        default: return nullptr;
        }
    }

private:
    static std::unique_ptr<DynamicModel> createModel1_6() {
        double c1, c2, c3, gain;
        std::cout << "  c1 = "; std::cin >> c1;
        std::cout << "  c2 = "; std::cin >> c2;
        std::cout << "  c3 = "; std::cin >> c3;
        std::cout << "  gain = "; std::cin >> gain;
        return std::make_unique<Model1_6>(c1, c2, c3, gain);
    }

    static std::unique_ptr<DynamicModel> createModel2_8() {
        double alpha, beta, gamma;
        std::cout << "  alpha = "; std::cin >> alpha;
        std::cout << "  beta = "; std::cin >> beta;
        std::cout << "  gamma = "; std::cin >> gamma;
        return std::make_unique<Model2_8>(alpha, beta, gamma);
    }

    static std::unique_ptr<DynamicModel> createModel3_10() {
        double decay, offset, step;
        std::cout << "  decay = "; std::cin >> decay;
        std::cout << "  offset = "; std::cin >> offset;
        std::cout << "  step = "; std::cin >> step;
        return std::make_unique<Model3_10>(decay, offset, step);
    }
};