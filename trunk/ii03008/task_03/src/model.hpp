#pragma once

class Model {
public:
    virtual ~Model() = default;
    virtual double step(double input) = 0;
    virtual double output() const = 0;
    virtual void reset() = 0;
};
