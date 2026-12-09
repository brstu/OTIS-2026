#ifndef OTIS_TASK02_MODEL_H
#define OTIS_TASK02_MODEL_H

#include <string>

class Model {
private:
    std::string label;

protected:
    explicit Model(std::string name) noexcept;

public:
    virtual ~Model();

    [[nodiscard]] const std::string& getName() const noexcept;
    virtual void reset() = 0;
    virtual double step(double controlInput) = 0;

    Model(const Model&) = delete;
    Model(Model&&) = delete;
    Model& operator=(const Model&) = delete;
    Model& operator=(Model&&) = delete;
};

#endif