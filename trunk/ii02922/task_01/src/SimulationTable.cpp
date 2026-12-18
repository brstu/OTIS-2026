#include "SimulationTable.h"

#include <utility>

#include "SimulationError.h"

SimulationTable::SimulationTable(std::vector<Sample> samples)
    : samples_(std::move(samples)) {}

SimulationTable::SimulationTable(std::initializer_list<Sample> samples)
    : samples_(samples) {}

bool SimulationTable::empty() const noexcept {
    return samples_.empty();
}

std::size_t SimulationTable::size() const noexcept {
    return samples_.size();
}

const Sample& SimulationTable::at(std::size_t index) const {
    return samples_.at(index);
}

const Sample& SimulationTable::operator[](std::size_t index) const noexcept {
    return samples_[index];
}

const std::vector<Sample>& SimulationTable::samples() const noexcept {
    return samples_;
}

void SimulationTable::add(const Sample& sample) {
    samples_.push_back(sample);
}

namespace {

void requireNotEmpty(const SimulationTable& table) {
    if (table.empty()) {
        throw SimulationError("Таблица результатов пуста");
    }
}

}  // namespace

double SimulationTable::minOutput() const {
    requireNotEmpty(*this);
    double value = samples_.front().y;
    for (const Sample& sample : samples_) {
        if (sample.y < value) {
            value = sample.y;
        }
    }
    return value;
}

double SimulationTable::maxOutput() const {
    requireNotEmpty(*this);
    double value = samples_.front().y;
    for (const Sample& sample : samples_) {
        if (sample.y > value) {
            value = sample.y;
        }
    }
    return value;
}

double SimulationTable::finalOutput() const {
    requireNotEmpty(*this);
    return samples_.back().y;
}
