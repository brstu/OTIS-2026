import csv
import sys

import matplotlib.pyplot as plt


def main():
    if len(sys.argv) != 3:
        raise SystemExit("Использование: python plot.py <входной CSV> <файл PNG>")

    steps = []
    setpoints = []
    errors = []
    controls = []
    outputs = []
    with open(sys.argv[1], newline="", encoding="utf-8") as csv_file:
        for row in csv.DictReader(csv_file):
            steps.append(int(row["step"]))
            setpoints.append(float(row["setpoint"]))
            errors.append(abs(float(row["error"])))
            controls.append(float(row["control"]))
            outputs.append(float(row["output"]))

    if not steps:
        raise SystemExit("В CSV нет результатов симуляции")

    figure, (output_axis, error_axis, control_axis) = plt.subplots(
        3, 1, figsize=(10, 9), sharex=True
    )
    output_axis.plot(steps, setpoints, "--", label="Заданное значение w")
    output_axis.plot(steps, outputs, label="Выход объекта y")
    output_axis.set_ylabel("Выход")
    output_axis.grid(True)
    output_axis.legend()

    error_axis.plot(steps, errors, color="tab:red", label="Абсолютная ошибка |e|")
    error_axis.set_ylabel("Абсолютная ошибка")
    error_axis.grid(True)
    error_axis.legend()

    control_axis.plot(steps, controls, color="tab:orange", label="Управление u")
    control_axis.set_xlabel("Шаг")
    control_axis.set_ylabel("Управление")
    control_axis.grid(True)
    control_axis.legend()

    figure.suptitle("Переходный процесс системы с ПИД-регулятором")
    figure.tight_layout()
    figure.savefig(sys.argv[2], dpi=150)
    print(f"График сохранен: {sys.argv[2]}")
    plt.show()


if __name__ == "__main__":
    main()
