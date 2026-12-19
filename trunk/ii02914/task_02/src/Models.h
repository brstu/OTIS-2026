#pragma once

namespace otis14 {
class Model {
public:
    virtual ~Model() = default;
    virtual const char* getTitle() const = 0;
    virtual double computeStep(double inputSignal) = 0;
    virtual void resetState() { currentValue = initialValue; }
    double value() const { return currentValue; }

protected:
    explicit Model(double initial) : initialValue(initial), currentValue(initial) {}
    void setValue(double next) { currentValue = next; }

private:
    const double initialValue;
    double currentValue;
};

class Model1_3 final : public Model {
public:
    Model1_3(double a1, double a2, double b, double initial = 0);
    const char* getTitle() const override { return "Model 1.3"; }
    double computeStep(double u) override;
    void resetState() override;
private:
    double a1;
    double a2;
    double b;
    double previous;
};

class Model2_7 final : public Model {
public:
    Model2_7(double a, double b, double eps, double initial = 0);
    const char* getTitle() const override { return "Model 2.7"; }
    double computeStep(double u) override;
private:
    double a;
    double b;
    double eps;
};

class Model3_1 final : public Model {
public:
    Model3_1(double a, double dt, double initial = 10);
    const char* getTitle() const override { return "Model 3.1"; }
    double computeStep(double u) override;
private:
    double a;
    double dt;
};
}
