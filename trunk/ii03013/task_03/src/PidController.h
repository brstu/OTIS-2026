/**
 * @file PidController.h
 * @brief Дискретный ПИД-регулятор (скоростной, или инкрементный, алгоритм).
 */
#pragma once

#include <limits>

/**
 * @brief Интерфейс регулятора.
 *
 * Выделен для того, чтобы цикл управления можно было тестировать,
 * подставляя вместо настоящего регулятора mock-объект Google Mock.
 */
class IController {
public:
    virtual ~IController() = default;

    /**
     * @brief Выполняет один такт регулирования.
     * @param error ошибка регулирования e(k) = w(k) - y(k).
     * @return управляющее воздействие u(k).
     */
    virtual double update(double error) = 0;

    /// @brief Сбрасывает внутреннее состояние регулятора в начальное.
    virtual void reset() = 0;
};

/**
 * @brief Параметры ПИД-регулятора.
 *
 * Закон регулирования в параллельной форме:
 * u(t) = Kp*e(t) + Ki*интеграл(e) + Kd*de/dt.
 */
struct PidParams {
    double kp = 1.0;   ///< пропорциональный коэффициент Kp
    double ki = 0.0;   ///< интегральный коэффициент Ki
    double kd = 0.0;   ///< дифференциальный коэффициент Kd
    double dt = 0.1;   ///< шаг квантования (дискретизации), с
    double uMin = -std::numeric_limits<double>::infinity();  ///< нижний предел управления
    double uMax = std::numeric_limits<double>::infinity();   ///< верхний предел управления
};

/**
 * @brief Дискретный ПИД-регулятор в инкрементной форме.
 *
 * На каждом шаге вычисляется приращение управляющего воздействия
 *
 *   du(k) = q0*e(k) + q1*e(k-1) + q2*e(k-2),
 *   u(k)  = u(k-1) + du(k),
 *
 * где
 *
 *   q0 = Kp + Ki*dt + Kd/dt,
 *   q1 = -Kp - 2*Kd/dt,
 *   q2 = Kd/dt.
 *
 * Это эквивалентно записи du = Kp*(e(k)-e(k-1)) + Ki*e(k)*dt
 * + Kd/dt*(e(k)-2*e(k-1)+e(k-2)). Хранить достаточно u(k-1), e(k-1), e(k-2).
 *
 * @par Защита от насыщения (anti-windup)
 * Выход ограничивается диапазоном [uMin; uMax], причём в памяти регулятора
 * остаётся уже ограниченное значение u(k-1). Поэтому интегральная составляющая
 * не накапливается, пока исполнительное устройство находится на пределе.
 */
class PidController final : public IController {
public:
    /**
     * @brief Создаёт регулятор.
     * @param params коэффициенты, шаг квантования и пределы управления.
     * @throws std::invalid_argument если коэффициенты не конечны, dt <= 0
     *         или uMin > uMax.
     */
    explicit PidController(const PidParams& params);

    /**
     * @brief Переводит классические параметры (K, T, Td) в параллельную форму.
     * @param k коэффициент передачи K (он же Kp).
     * @param tI постоянная интегрирования T (бесконечность отключает интегральную часть).
     * @param tD постоянная дифференцирования Td (0 отключает дифференциальную часть).
     * @param dt шаг квантования.
     * @return параметры с Kp = K, Ki = K/T, Kd = K*Td.
     * @throws std::invalid_argument если tI <= 0 или tD < 0.
     */
    static PidParams fromClassical(double k, double tI, double tD, double dt);

    double update(double error) override;
   void reset() override;

    /// @return последнее вычисленное (ограниченное) управляющее воздействие.
    double lastOutput() const;

    /// @return коэффициент q0 разностного уравнения.
    double q0() const;
    /// @return коэффициент q1 разностного уравнения.
    double q1() const;
    /// @return коэффициент q2 разностного уравнения.
    double q2() const;

    /// @return параметры регулятора.
    const PidParams& params() const;

private:
    PidParams params_;
    double q0_ = 0.0;
    double q1_ = 0.0;
    double q2_ = 0.0;
    double prevError1_ = 0.0;  ///< e(k-1)
    double prevError2_ = 0.0;  ///< e(k-2)
    double output_ = 0.0;      ///< u(k-1), уже ограниченное
};