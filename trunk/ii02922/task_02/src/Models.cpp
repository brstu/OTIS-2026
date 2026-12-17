#include "Models.h"

#include <stdexcept>

#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"

std::unique_ptr<Model> makeModel(const std::string& id, double a, double b) {
    if (id == model_ids::kModel11) {
        return std::make_unique<Model1_1>(a, b);
    }
    if (id == model_ids::kModel25) {
        return std::make_unique<Model2_5>(a, b);
    }
    if (id == model_ids::kModel39) {
        return std::make_unique<Model3_9>(b);
    }
    throw std::invalid_argument("Неизвестная модель: " + id +
                                " (доступны 1.1, 2.5, 3.9)");
}

std::vector<std::string> availableModels() {
    return {model_ids::kModel11, model_ids::kModel25, model_ids::kModel39};
}
