"""Построение переходного процесса по таблице, записанной программой C++."""

import csv
import os
from pathlib import Path

import matplotlib

if os.name == "nt":
    # Сохраняем PNG и при отсутствии оконной среды. Окно создаём явно ниже.
    matplotlib.use("Agg")

import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator

INK = "#152d43"
BLUE = "#0969bf"
RUST = "#bb481f"
GREEN = "#147458"


def read_data(path):
    """Прочитать числовые столбцы CSV без пересчёта модели."""
    with path.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    return {key: [float(row[key]) for row in rows] for key in rows[0]}


def chart(temp_color=BLUE, control_color=RUST):
    """Создать общее поле с двумя шкалами и одной осью времени."""
    fig, temp = plt.subplots(figsize=(10, 5.8))
    control = temp.twinx()
    fig.subplots_adjust(top=0.74, left=0.10, right=0.90, bottom=0.13)
    for axis, color, unit in ((temp, temp_color, "Температура, °C"),
                              (control, control_color, "Управление, у. е.")):
        axis.set_ylabel(unit, color=color, labelpad=10)
        axis.spines["top"].set_visible(False)
        axis.spines[["left", "bottom", "right"]].set_color("#b6c6d3")
        axis.tick_params(axis="y", colors=color, length=0, pad=7)
        axis.yaxis.set_major_locator(MaxNLocator(nbins=6, min_n_ticks=3))
        axis.margins(x=0)
    temp.grid(axis="y", color="#dbe4ec", linewidth=0.8)
    temp.set_axisbelow(True)
    temp.tick_params(axis="x", colors="#465d70", length=0, pad=7)
    temp.set_xlabel("Время, с", color=INK, labelpad=7)
    return fig, temp, control


def draw(data):
    """Сопоставить температуру на шаге k и сигнал на интервале (k−1, k]."""
    time = data["time_s"]
    y = data["y_C"]
    target = data["target_C"][0]
    eps = data["epsilon_C"][0]
    fig, temp, control = chart()
    fig.text(0.055, 0.915, f"Модель {data['model'][0]:g}   /   Переходный процесс",
             fontsize=18, weight="bold", color=INK)
    gains = "     ".join(f"{name} = {data[name.lower()][0]:g}" for name in ("Kp", "Ki", "Kd"))
    fig.text(0.055, 0.855, gains, fontsize=11, color="#455d70")
    fig.text(0.96, 0.855, f"В конце опыта   {y[-1]:.3f} °C", ha="right", color=BLUE, fontsize=11)
    temp.plot(time, y, color=BLUE, lw=2.4, label="Температура")
    temp.scatter(time[-1], y[-1], s=30, color=BLUE, clip_on=False)
    temp.axhline(target, color=GREEN, linestyle="--", lw=1.6, label=f"Уставка {target:g} °C",
                 zorder=1.8)
    if eps:
        temp.axhspan(target - eps, target + eps, color=GREEN, alpha=0.16, label=f"Допуск ±{eps:g} °C")
    temp.set_ylim(min(0, min(y) * 1.1), max(max(y), target + eps) * 1.12)
    control.stairs(data["u"][1:], time, baseline=None, color=RUST, lw=2, label="Управление")
    control.set_ylim(0, max(data["u"]) * 1.32 or 1)
    fig.legend(loc="upper center", bbox_to_anchor=(0.5, 0.83), ncol=4,
               frameon=False, handlelength=2.6, labelcolor=INK)
    return fig


def show_window(fig):
    """Показать график в отдельном окне с масштабированием и дождаться закрытия."""
    import tkinter as tk
    from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg, NavigationToolbar2Tk

    window = tk.Tk()
    try:
        window.title("ПИД-регулятор — температура и управление")
        canvas = FigureCanvasTkAgg(fig, master=window)
        NavigationToolbar2Tk(canvas, window)
        canvas.get_tk_widget().pack(fill=tk.BOTH, expand=True)
        canvas.draw()
        window.protocol("WM_DELETE_WINDOW", window.quit)
        window.lift()
        window.mainloop()
    finally:
        window.destroy()


def main():
    """Сохранить рисунок и открыть окно графика, при необходимости запустить просмотрщик."""
    fig = draw(read_data(Path("results.csv")))
    path = Path("response.png").resolve()
    fig.savefig(path, dpi=165)
    print(f"График сохранён в {path}", flush=True)
    if os.name == "nt":
        try:
            show_window(fig)
        except Exception as error:
            print(f"Окно графика недоступно ({error}). Открываю PNG в Windows.", flush=True)
            os.startfile(str(path))
    else:
        plt.show(block=True)
    plt.close(fig)


if __name__ == "__main__":
    main()
