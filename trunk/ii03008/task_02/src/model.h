#pragma once

#include <string>

class Model {
public:
    virtual ~Model() = default;
    // Интерфейс модели для лабораторной работы №2.
    virtual double step(double input) = 0;
    virtual void reset() = 0;
    virtual std::string getName() const = 0;
};
