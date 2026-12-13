#pragma once

class ISignalSource {
public:
    ISignalSource() = default;
    ISignalSource(const ISignalSource&) = delete;
    ISignalSource& operator=(const ISignalSource&) = delete;
    ISignalSource(ISignalSource&&) = delete;
    ISignalSource& operator=(ISignalSource&&) = delete;
    virtual ~ISignalSource() = default;

    virtual double getSignal(int stepIndex) const = 0;
};