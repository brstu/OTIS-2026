<p align="center">Министерство образования Республики Беларусь</p>
<p align="center">Учреждение образования</p>
<p align="center">“Брестский Государственный технический университет”</p>
<p align="center">Кафедра ИИТ</p>

<br><br><br><br><br><br>

<p align="center">Лабораторная работа №1</p>
<p align="center">По дисциплине “Общая теория интеллектуальных систем”</p>
<p align="center">Тема: “Моделирования температуры объекта”</p>

<br><br><br><br><br>

<p align="right">Выполнил:</p>
<p align="right">Студент 2 курса</p>
<p align="right">Группы ИИ-30</p>
<p align="right">Кулешов Н.С.</p>
<p align="right">Проверил:</p>
<p align="right">Дворанинович Д. А.</p>

<br><br><br><br><br>

<p align="center">Брест 2026</p>

---

# Отчёт по ЛР №1 (ii03009, вариант 8)

## Постановка и состав варианта

Необходимо реализовать моделирование динамического объекта на C++17 для трёх уравнений из варианта 8:

| Код модели | Название | Разностное уравнение |
| --- | --- | --- |
| 1.8 | Линейная авторегрессионная модель (ARX) | $y(t+1) = a_1 y(t) + a_2 y(t-1) + b_1 u(t) + b_2 u(t-1)$ |
| 2.10 | Нелинейная модель с гиперболическим тангенсом | $y(t+1) = a \tanh(y(t)) + b u(t)^3$ |
| 3.2 | Интегратор с постоянным коэффициентом | $y(t+1) = y(t) + dt \cdot b u(t)$ |

Поддерживаемые типы входного сигнала $u(\tau)$ в пространстве имён `SignalGenerator`:

* **Ступенчатое воздействие:** $u(\tau) = A$
* **Импульсное воздействие:** $u(0) = A$, иначе $0$
* **Гармоническое воздействие:** $u(\tau) = A \sin(\tau)$

## Устройство программы

Вся иерархия построена вокруг абстрактного базового класса `PlantModel` (`src/Model.h`), который задаёт единый контракт вычисления такта `advance(uNow, uPrev1, uPrev2)` и сброса состояния `clearState()`. Наследниками выступают `Model1_8`, `Model2_10` и `Model3_2`.

```mermaid
classDiagram
    class PlantModel {
        <<abstract>>
        +advance(uNow, uPrev1, uPrev2) double
        +clearState() void
        +title() string
    }
    class Model1_8 {
        -kA1_ double
        -kA2_ double
        -kB1_ double
        -kB2_ double
        -prevY1_ double
        -prevY2_ double
        +advance(...) double
        +clearState() void
    }
    class Model2_10 {
        -kB_ double
        -lastY_ double
        +advance(...) double
        +clearState() void
    }
    class Model3_2 {
        -kB_ double
        -stateY_ double
        +advance(...) double
        +clearState() void
    }
    PlantModel <|-- Model1_8
    PlantModel <|-- Model2_10
    PlantModel <|-- Model3_2