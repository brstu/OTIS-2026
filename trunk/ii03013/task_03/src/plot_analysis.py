"""Графики инженерного анализа (настройка ПИД-регулятора).

Читает таблицы analysis_*.csv из doc/data (их создаёт утилита task_03_tuning)
и сохраняет рисунки в doc/images. Аргументы командной строки не используются,
поэтому все пути фиксированы и лежат внутри каталога проекта.
"""
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")  # без окна: скрипт запускается из run_all.bat
import matplotlib.pyplot as plt

PROJECT_DIR = Path(__file__).resolve().parent.parent
DATA_DIR = PROJECT_DIR / "doc" / "data"
IMAGES_DIR = PROJECT_DIR / "doc" / "images"
IMAGES_DIR.mkdir(parents=True, exist_ok=True)

TIME_AXIS_LABEL = "Время t, с"
SETPOINT_ONE_LABEL = "Заданное значение w = 1"


def read_table(name):
    """Возвращает словарь {заголовок столбца: список чисел}."""
    path = DATA_DIR / name
    with path.open("r", encoding="utf-8", newline="") as file:
        reader = csv.DictReader(file)
        columns = {key: [] for key in reader.fieldnames}
        for row in reader:
            for key in columns:
                columns[key].append(float(row[key]))
    return columns


def save(fig, name):
    fig.tight_layout()
    fig.savefig(IMAGES_DIR / name, dpi=150)
    plt.close(fig)
    print(f"Сохранён рисунок: {IMAGES_DIR / name}")


def plot_ptrials():
    data = read_table("analysis_ptrials.csv")
    fig, ax = plt.subplots(figsize=(10, 6))
    for label, values in data.items():
        if label != "time":
            ax.plot(data["time"], values, label=label)
    ax.axhline(1.0, color="k", linestyle="--", linewidth=1, label=SETPOINT_ONE_LABEL)
    ax.set_ylim(-0.5, 2.5)
    ax.set_xlabel(TIME_AXIS_LABEL)
    ax.set_ylabel("Выход y(t)")
    ax.set_title("Шаг 1. Пробы П-регулятора: поиск критического коэффициента Ku")
    ax.grid(True)
    ax.legend(ncol=2)
    save(fig, "tuning_p_trials.png")


def plot_step_responses(table, title, filename, ylim=None):
    data = read_table(table)
    fig, ax = plt.subplots(figsize=(10, 6))
    for label, values in data.items():
        if label != "time":
            ax.plot(data["time"], values, label=label)
    ax.axhline(1.0, color="k", linestyle="--", linewidth=1, label=SETPOINT_ONE_LABEL)
    if ylim:
        ax.set_ylim(*ylim)
    ax.set_xlabel(TIME_AXIS_LABEL)
    ax.set_ylabel("Выход y(t)")
    ax.set_title(title)
    ax.grid(True)
    ax.legend()
    save(fig, filename)


def plot_two_panel(table, title, filename, output_prefix="y", control_prefix="u"):
    data = read_table(table)
    fig, (ax_y, ax_u) = plt.subplots(2, 1, figsize=(10, 8), sharex=True)
    for label, values in data.items():
        if label.startswith(output_prefix):
            ax_y.plot(data["time"], values, label=label)
        elif label.startswith(control_prefix):
            ax_u.plot(data["time"], values, label=label)
    return fig, ax_y, ax_u, title, filename


def finish_two_panel(fig, ax_y, ax_u, title, filename):
    ax_y.set_ylabel("Температура y(t)")
    ax_y.set_title(title)
    ax_y.grid(True)
    ax_y.legend(loc="lower right")
    ax_u.set_xlabel(TIME_AXIS_LABEL)
    ax_u.set_ylabel("Управление u(t)")
    ax_u.grid(True)
    ax_u.legend(loc="center right")
    save(fig, filename)


def plot_setpoints():
    fig, ax_y, ax_u, title, filename = plot_two_panel(
        "analysis_setpoints.csv",
        "Переходные процессы при разных заданных температурах (ПИД, Kp = 2.5, Ki = 2.5, Kd = 0.2)",
        "tuning_setpoints.png",
    )
    for w, color in ((20, "C0"), (50, "C1"), (80, "C2")):
        ax_y.axhline(w, color=color, linestyle=":", linewidth=1)
    ax_u.axhline(100, color="k", linestyle="--", linewidth=1, label="Предел исполнительного устройства")
    finish_two_panel(fig, ax_y, ax_u, title, filename)


def plot_plants():
    fig, ax_y, ax_u, title, filename = plot_two_panel(
        "analysis_plants.csv",
        "Переключение объекта управления: заданная температура w = 50",
        "tuning_plants.png",
    )
    ax_y.axhline(50, color="k", linestyle="--", linewidth=1, label="Заданное значение w = 50")
    finish_two_panel(fig, ax_y, ax_u, title, filename)


def plot_limit():
    fig, ax_y, ax_u, title, filename = plot_two_panel(
        "analysis_limit.csv",
        "Влияние ограничения исполнительного устройства (w = 80)",
        "tuning_limit.png",
    )
    ax_y.axhline(80, color="k", linestyle="--", linewidth=1, label="Заданное значение w = 80")
    finish_two_panel(fig, ax_y, ax_u, title, filename)


if __name__ == "__main__":
    plot_ptrials()
    plot_step_responses(
        "analysis_zn.csv",
        "Шаг 2. Настройка по таблице Циглера-Никольса (П, ПИ, ПИД)",
        "tuning_zn.png",
        ylim=(0.0, 2.0),
    )
    plot_step_responses(
        "analysis_refine.csv",
        "Шаг 3. Последовательное уточнение коэффициентов (шаги А, Б, В)",
        "tuning_refine.png",
        ylim=(0.0, 2.0),
    )
    plot_setpoints()
    plot_plants()
    plot_limit()