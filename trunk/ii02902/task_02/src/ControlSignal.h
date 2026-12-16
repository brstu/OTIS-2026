#ifndef OTIS_II02902_TASK02_CONTROL_SIGNAL_H
#define OTIS_II02902_TASK02_CONTROL_SIGNAL_H

#include <cstddef>

class ControlSignal {
public:
    ControlSignal() = default;
    virtual ~ControlSignal() = default;

    ControlSignal(const ControlSignal&) = delete;
    ControlSignal& operator=(const ControlSignal&) = delete;
    ControlSignal(ControlSignal&&) = delete;
    ControlSignal& operator=(ControlSignal&&) = delete;

    [[nodiscard]] virtual double sampleAt(std::size_t tick) const = 0;
};

#endif // OTIS_II02902_TASK02_CONTROL_SIGNAL_H
