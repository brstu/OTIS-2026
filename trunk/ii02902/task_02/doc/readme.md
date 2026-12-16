<p align="center">Министерство образования Республики Беларусь</p>
<p align="center">Учреждение образования</p>
<p align="center">«Брестский государственный технический университет»</p>
<p align="center">Кафедра ИИТ</p>
<br><br><br><br><br><br><br>
<p align="center">Лабораторная работа №2</p>
<p align="center">По дисциплине «Общая теория интеллектуальных систем»</p>
<p align="center">Тема: «Модульное тестирование программы моделирования управляемого объекта»</p>
<br><br><br><br><br>
<p align="right">Выполнил:</p>
<p align="right">Студент 2 курса</p>
<p align="right">Группы ИИ-29</p>
<p align="right">Фамилия И.О.</p>
<p align="right">Проверил:</p>
<p align="right">Дворанинович Д.А.</p>
<br><br><br><br><br>
<p align="center">Брест 2026</p>

---

## 1. Цель работы

Расширить программу моделирования из ЛР №1 (вариант 2) модулем аналитической проверки устойчивости на Z-плоскости, разработать набор модульных тестов с использованием **Google Test** и **Google Mock**, настроить локальную автоматизацию сборки и тестирования (`run_tests.bat`) и оценить покрытие кода тестами.

## 2. Постановка задачи и анализ устойчивости

В работе реализованы модели **варианта 2**:
* **Model 1.2** (линейная модель с чистым запаздыванием $k \ge 1$): $y_{\tau+1} = a y_\tau + b u_{\tau-k}$.
* **Model 2.4** (нелинейная логарифмическая модель): $y_{\tau+1} = a y_\tau \cdot \cos(y_\tau) + b \ln(1 + |u_\tau|)$.
* **Model 3.6** (дифференциальное уравнение, метод Эйлера): $\frac{dy}{dt} = a y^3 + b u$.

### Критерий устойчивости для Model 1.2 (Z-плоскость)

После Z-преобразования уравнения $y_{\tau+1} = a y_\tau + b u_{\tau-k}$ при нулевых начальных условиях передаточная функция имеет вид: $W(z) = \frac{b}{z^k(z - a)}$.

Характеристическое уравнение $z^k(z - a) = 0$ даёт полюса $z_1 = a$ и $z_{2,\dots,k+1} = 0$ (кратности $k$). Полюса в начале координат всегда лежат внутри единичного круга ($|0| < 1$), поэтому:
* при $|a| < 1$ система асимптотически устойчива;
* при $|a| = 1$ система находится на границе устойчивости;
* при $|a| > 1$ процесс расходится, и модуль `StabilityAnalyzer::verifyAndWarn()` выводит предупреждение `[WARNING]` в консоль перед началом симуляции.

## 3. UML-диаграмма классов

```mermaid
classDiagram
    class DynamicSystem {
        <<abstract>>
        -string systemTitle
        +nextValue(double input)* double
        +restoreInitial()* void
        +title() string
    }
    class DelayedLinearModel {
        -double coeffA, coeffB
        -size_t delaySteps
        -deque~double~ inputHistory
        +nextValue(double input) double
        +restoreInitial() void
    }
    class LogCosineModel {
        -double coeffA, coeffB
        -double initialState, currentState
        +nextValue(double input) double
        +restoreInitial() void
    }
    class CubicEulerModel {
        -double coeffA, coeffB, timeStep
        -double initialState, currentState
        +nextValue(double input) double
        +restoreInitial() void
    }
    class ControlSignal {
        <<interface>>
        +sampleAt(size_t tick)* double
    }
    class ConstantDrive {
        -double level
        +sampleAt(size_t tick) double
    }
    class UnitImpulseDrive {
        -double peak
        +sampleAt(size_t tick) double
    }
    class SineWaveDrive {
        -double amplitude, omega
        +sampleAt(size_t tick) double
    }
    class StabilityAnalyzer {
        +evaluate(double a, size_t k)$ StabilityReport
        +isStable(double a)$ bool
        +verifyAndWarn(double a, size_t k, ostream out)$ bool
    }

    DynamicSystem <|-- DelayedLinearModel
    DynamicSystem <|-- LogCosineModel
    DynamicSystem <|-- CubicEulerModel
    ControlSignal <|.. ConstantDrive
    ControlSignal <|.. UnitImpulseDrive
    ControlSignal <|.. SineWaveDrive