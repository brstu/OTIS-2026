#ifndef OTIS_II02902_TASK02_DYNAMIC_SYSTEM_H
#define OTIS_II02902_TASK02_DYNAMIC_SYSTEM_H

#include <string>

class DynamicSystem {
private:
    std::string systemTitle;

protected:
    explicit DynamicSystem(std::string titleValue) noexcept;

public:
    virtual ~DynamicSystem();

    DynamicSystem(const DynamicSystem&) = delete;
    DynamicSystem& operator=(const DynamicSystem&) = delete;
    DynamicSystem(DynamicSystem&&) = delete;
    DynamicSystem& operator=(DynamicSystem&&) = delete;

    [[nodiscard]] virtual double nextValue(double input) = 0;
    virtual void restoreInitial() = 0;
    [[nodiscard]] const std::string& title() const noexcept;
};

#endif // OTIS_II02902_TASK02_DYNAMIC_SYSTEM_H
