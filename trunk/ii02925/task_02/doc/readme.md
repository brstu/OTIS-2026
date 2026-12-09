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
<p align="right">Таран П.Д.</p>
<p align="right">Проверил:</p>
<p align="right">Дворанинович Д.А.</p>
<br><br><br><br><br>
<p align="center">Брест 2026</p>

---

## 1. Цель работы

Расширить программу из ЛР №1 (вариант 8) аналитическим модулем проверки устойчивости на Z-плоскости, освоить модульное тестирование на C++ с использованием **Google Test** и **Google Mock**, настроить локальную автоматизацию сборки и запуска тестов через `run_tests.bat` и измерить покрытие кода тестами.

## 2. Постановка задачи

1. Аналитически определить критерий устойчивости линейной модели варианта 8 (`Model 1.8`) на Z-плоскости и реализовать модуль `StabilityAnalyzer`, выводящий предупреждение при неустойчивых параметрах до начала симуляции.
2. Написать модульные тесты для моделей (`Model 1.8`, `Model 2.10`, `Model 3.2`), генераторов сигналов и модуля анализа устойчивости.
3. Использовать **параметризованные тесты** (`TEST_P`) для проверки сходимости и областей Z-плоскости.
4. Использовать **mock-объекты** (**Google Mock**) для тестирования режимов управления (ступенчатый, импульсный, гармонический).
5. Создать `run_tests.bat` для локальной автоматизации сборки и прогона тестов.
6. Измерить покрытие кода тестами (**OpenCppCoverage**).

### Критерий устойчивости для Model 1.8

Уравнение линейной модели: $y_{\tau+1} = a_1 y_\tau + a_2 y_{\tau-1} + b_1 u_\tau + b_2 u_{\tau-1}$.

Передаточная функция после Z-преобразования: $W(z) = \frac{b_1 z + b_2}{z^2 - a_1 z - a_2}$.

Характеристическое уравнение: $z^2 - a_1 z - a_2 = 0$, корни (полюса): $z_{1,2} = \frac{a_1 \pm \sqrt{a_1^2 + 4a_2}}{2}$.

* Система асимптотически устойчива при $\vert{}z_1\vert{} < 1$ и $\vert{}z_2\vert{} < 1$.
* При $\vert{}z_i\vert{} = 1$ система находится на границе устойчивости; при $\vert{}z_i\vert{} > 1$ процесс расходится, и `StabilityAnalyzer::checkAndWarn()` выводит предупреждение `[WARNING]` в консоль до старта симуляции.

## 3. UML-диаграмма классов

```mermaid
classDiagram
    class Model {
        <<abstract>>
        -string modelName
        +step(double u)* double
        +reset()* void
        +getName() string
    }
    class Model1_8 {
        -double a1, a2, b1, b2
        -double yInit, yCurr, yPrev, uPrev
        +step(double u) double
        +reset() void
    }
    class Model2_10 {
        -double a, b, yInit, yCurr
        +step(double u) double
        +reset() void
    }
    class Model3_2 {
        -double b, dt, yInit, yCurr
        +step(double u) double
        +reset() void
    }
    class ISignalSource {
        <<interface>>
        +getSignal(int stepIndex)* double
    }
    class StepSignal {
        -double amplitude
        +getSignal(int stepIndex) double
    }
    class ImpulseSignal {
        -double amplitude
        +getSignal(int stepIndex) double
    }
    class HarmonicSignal {
        -double amplitude, frequency
        +getSignal(int stepIndex) double
    }
    class StabilityAnalyzer {
        +computeRoots(double a1, double a2)$
        +isStable(double a1, double a2)$ bool
        +checkAndWarn(double a1, double a2, ostream out)$ bool
    }

    Model <|-- Model1_8
    Model <|-- Model2_10
    Model <|-- Model3_2
    ISignalSource <|.. StepSignal
    ISignalSource <|.. ImpulseSignal
    ISignalSource <|.. HarmonicSignal
```

---

## 4. Описание тестов

Все модульные тесты размещены в файле `test/test_models.cpp` (8 тестовых наборов):

| Набор тестов | Кол-во тестов | Что проверяет |
| --- | :---: | --- |
| `LinearModelTest` | 4 | ручной расчёт `Model 1.8`, состояние покоя, `reset()`, `NaN`/`Inf` |
| `LinearModelConvergenceTest` (`TEST_P`) | 4 | сходимость `Model 1.8` к $y^* = \frac{(b_1+b_2)u}{1-a_1-a_2}$ на 4 наборах данных |
| `NonLinearModelTest` | 5 | ручной расчёт `Model 2.10`, границы насыщения `tanh(y)`, симметрия $u^3$, `reset()`, `NaN` |
| `DiffEquationTest` | 4 | метод Эйлера vs аналитическое решение $y(t) = y_0 + b \cdot u \cdot t$, покой, `reset()`, `dt <= 0` |
| `StabilityAnalyzerTest` | 5 | комплексные полюса, устойчивая область, граница $\Vert{}z\Vert{}=1$, расхождение $\Vert{}z\Vert{}>1$, `NaN` |
| `StabilityZPlaneParamTest` (`TEST_P`) | 6 | классификация 6 областей Z-плоскости (внутри, на окружности, снаружи) |
| `SimulationMockTest` (Google Mock) | 3 | ступенчатый, импульсный и гармонический режимы через `MockSignalSource` |
| `SimulationRealSignalsTest` | 2 | `StepSignal`, `ImpulseSignal`, `HarmonicSignal` и проверка некорректных параметров |
| **Итого** | **33** | — |

**Параметризованные тесты (`TEST_P`):**
* `StableParameterSets/LinearModelConvergenceTest.ConvergesToTheoreticalSteadyState` — 4 набора устойчивых коэффициентов `Model 1.8`.
* `ZPlaneRegions/StabilityZPlaneParamTest.ClassifiesZPlaneRegionsCorrectly` — 6 контрольных точек Z-плоскости (вещественные, комплексные, граничные $\vert{}z\vert{} = 1$ и неустойчивые корни).

**Mock-объект (Google Mock):** `MockSignalSource` наследует интерфейс `ISignalSource` и использует `MOCK_METHOD(double, getSignal, (int stepIndex), (const, override))` для подмены ступенчатого, импульсного и гармонического воздействий и проверки количества вызовов в `runSimulation`.

---

## 5. Локальная автоматизация

Скрипт **`run_tests.bat`** (расположен в `trunk/ii02925/task_02/`):
1. Создаёт каталог `build/`.
2. Конфигурирует проект через `cmake ../src` (автоматически загружает Google Test / Google Mock через `FetchContent`).
3. Собирает библиотеку, программу и тесты: `cmake --build . --config Debug`.
4. Запускает все 33 теста через `ctest -C Debug -V --output-junit test_report.xml` и формирует отчёт.

**Запуск:**

```bat
run_tests.bat
```

**Содержимое скрипта:**

```bat
@echo off
echo =================================================
echo   Compiling project and Google Test suite...
echo =================================================

if not exist build mkdir build
cd build

cmake ../src
if %errorlevel% neq 0 (
    echo [ERROR] CMake configuration failed!
    cd ..
    pause
    exit /b 1
)

cmake --build . --config Debug
if %errorlevel% neq 0 (
    echo [ERROR] Build failed!
    cd ..
    pause
    exit /b 1
)

echo =================================================
echo   Running Google Test via CTest...
echo =================================================

ctest -C Debug -V --output-junit test_report.xml
if %errorlevel% neq 0 (
    echo [ERROR] Some unit tests failed!
    cd ..
    pause
    exit /b 1
)

echo =================================================
echo   All tests PASSED! Report: build\test_report.xml
echo =================================================
cd ..
pause
```

---

## 6. Тестовое покрытие и результаты

Анализ покрытия выполнен инструментом **OpenCppCoverage v0.9.9.0** по тестируемым модулям каталога `src/` (139 из 139 исполняемых строк).

* **Способ запуска:** Локальный скрипт (`run_tests.bat`)
* **Всего модульных тестов:** 33
* **Успешно пройденных тестов:** 33 / 33

| Модуль / Класс | Покрытие строк (Line Coverage) | Покрытие функций (Func Coverage) | Статус |
| --- | :---: | :---: | :---: |
| `LinearModels.cpp` | 100.0 % | 100.0 % | OK |
| `NonLinearModels.cpp` | 100.0 % | 100.0 % | OK |
| `DiffEquations.cpp` | 100.0 % | 100.0 % | OK |
| `StabilityAnalyzer.cpp` | 100.0 % | 100.0 % | OK |
| `Simulation.cpp` | 100.0 % | 100.0 % | OK |
| **Итоговый результат** | **100.0 %** | **100.0 %** | **Success** |

**Скриншот `run_tests.bat`:**

![run_tests](run_tests_output.png)

**Скриншот отчёта покрытия:**

![coverage](coverage_report.png)

---

## 7. Выводы

В ходе работы:
1. Реализован аналитический модуль анализа устойчивости `StabilityAnalyzer` на Z-плоскости для `Model 1.8` с выводом предупреждения до начала симуляции.
2. Освоены фреймворки **Google Test** и **Google Mock** для модульного тестирования C++.
3. Написано **33 теста** для 3 моделей, генераторов сигналов и анализатора устойчивости, включая параметризованные тесты (`TEST_P`) и моки (`MOCK_METHOD`).
4. Настроена локальная автоматизация сборки и тестирования через `run_tests.bat`.
5. Достигнуто **100% покрытие кода** по всем тестируемым модулям, все тесты проходят стабильно.

**Цель работы достигнута.**