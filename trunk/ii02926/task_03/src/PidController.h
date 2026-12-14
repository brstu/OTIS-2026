/**
 * @file PidController.h
 * @brief Дискретный ПИД-регулятор («алгоритм скорости») с ограничением выхода.
 *
 * Закон управления (приращение управляющего воздействия):
 * @f[
 *   \Delta u_t = K_p (e_t - e_{t-1}) + K_i e_t \Delta t
 *              + \frac{K_d}{\Delta t} (e_t - 2 e_{t-1} + e_{t-2}),
 *   \qquad u_t = \mathrm{clamp}(u_{t-1} + \Delta u_t,\ u_{min},\ u_{max}).
 * @f]
 * Ошибка: @f$ e_t = w_t - y_t @f$.
 *
 * Прижатое к границам значение @f$ u_t @f$ запоминается как @f$ u_{t-1} @f$,
 * поэтому интегральная составляющая не «накручивается» за пределы актуатора
 * (anti-windup).
 */
#ifndef OTIS_II02926_TASK03_PID_CONTROLLER_H
#define OTIS_II02926_TASK03_PID_CONTROLLER_H

/**
 * @brief Дискретный ПИД-регулятор в рекуррентной (инкрементной) форме.
 *
 * Хранит только @f$ u_{t-1} @f$, @f$ e_{t-1} @f$ и @f$ e_{t-2} @f$.
 * Частные случаи получаются обнулением коэффициентов:
 * @f$ K_i = K_d = 0 @f$ даёт П-регулятор, @f$ K_d = 0 @f$ даёт ПИ-регулятор.
 */
class PidController {
public:
    /** @brief Параметры регулятора. */
    struct Config {
        double kp = 0.0;    ///< Коэффициент пропорциональной части @f$ K_p @f$.
        double ki = 0.0;    ///< Коэффициент интегральной части @f$ K_i @f$.
        double kd = 0.0;    ///< Коэффициент дифференциальной части @f$ K_d @f$.
        double dt = 1.0;    ///< Шаг квантования @f$ \Delta t @f$, строго больше нуля.
        double uMin = -20.0; ///< Нижний предел управляющего воздействия.
        double uMax = 20.0;  ///< Верхний предел управляющего воздействия.
    };

    /**
     * @brief Проверяет параметры на корректность.
     * @param cfg Проверяемые параметры.
     * @return true, если все поля конечны, @f$ \Delta t > 0 @f$ и @f$ u_{min} < u_{max} @f$.
     */
    static bool isValid(const Config& cfg) noexcept;

    /**
     * @brief Создаёт регулятор с нулевой историей.
     * @param cfg Параметры регулятора.
     * @throws std::invalid_argument если isValid(cfg) возвращает false.
     */
    explicit PidController(const Config& cfg);

    /**
     * @brief Один такт регулирования.
     * @param w Заданное значение (уставка).
     * @param y Текущее измеренное значение выхода объекта.
     * @return Управляющее воздействие @f$ u_t @f$ в пределах [uMin, uMax].
     *
     * Если @p w или @p y не является конечным числом (объект «разошёлся»),
     * регулятор удерживает прежний выход и не меняет историю ошибок.
     */
    double step(double w, double y);

    /** @brief Сбрасывает память регулятора (@f$ u_{t-1}=e_{t-1}=e_{t-2}=0 @f$). */
    void reset() noexcept;

    /** @return Параметры регулятора. */
    const Config& config() const noexcept { return cfg_; }

    /** @return Последнее выданное управляющее воздействие @f$ u_{t-1} @f$. */
    double lastControl() const noexcept { return uPrev_; }

    /** @return Последняя вычисленная ошибка @f$ e_{t-1} @f$. */
    double lastError() const noexcept { return ePrev1_; }

private:
    Config cfg_;           ///< Параметры регулятора.
    double uPrev_ = 0.0;   ///< @f$ u_{t-1} @f$.
    double ePrev1_ = 0.0;  ///< @f$ e_{t-1} @f$.
    double ePrev2_ = 0.0;  ///< @f$ e_{t-2} @f$.
};

#endif // OTIS_II02926_TASK03_PID_CONTROLLER_H
