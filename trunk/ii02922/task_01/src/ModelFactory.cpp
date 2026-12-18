#include "ModelFactory.h"

#include <stdexcept>

#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"

std::unique_ptr<Model> ModelFactory::create(std::string_view id, double a,
                                            double b) {
    if (id == "1.1") {
        return std::make_unique<Model1_1>(a, b);
    }
    if (id == "2.5") {
        return std::make_unique<Model2_5>(a, b);
    }
    if (id == "3.9") {
        return std::make_unique<Model3_9>(b);
    }
    throw std::invalid_argument(
        "Неизвестная модель (доступны 1.1, 2.5, 3.9)");
}
