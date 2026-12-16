#!/usr/bin/env python3
"""Генерация CSV-таблиц и графиков переходных процессов для отчёта ЛР №3 (вариант 2).

Запускает собранный pid_sim с разными параметрами, сохраняет таблицы в
results/*.csv, показатели качества в results/metrics.txt и строит графики
(Matplotlib) в doc/images/*.png.

Использование:  python scripts/plot_results.py <путь к pid_sim[.exe]>
"""
import csv
import os
import subprocess
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

plt.rcParams.update({"font.size": 13, "axes.titlesize": 15, "axes.labelsize": 13,
                     "legend.fontsize": 12, "lines.linewidth": 2.2})

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
RES = os.path.join(ROOT, "results")
IMG = os.path.join(ROOT, "doc", "images")
os.makedirs(RES, exist_ok=True)
os.makedirs(IMG, exist_ok=True)
EXE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "build", "pid_sim")

# Итоговые коэффициенты (Kp, Ki, Kd), найденные подбором — см. doc/readme.md
FINAL = {"linear": (1.5, 0.15, 3.0), "nonlinear": (0.1, 0.2, 0.0), "ode": (1.0, 0.05, 0.2)}
TITLES = {"linear": "Линейная 1.2 (запаздывание)", "nonlinear": "Нелинейная 2.4 (cos + ln)",
          "ode": "Дифференциальная 3.6 (Эйлер)"}
SETPOINTS = [10, 20, 30]
Y_TEMP_LABEL = Y_TEMP_LABEL
LOG = open(os.path.join(RES, "metrics.txt"), "w", encoding="utf-8")


def log(text):
    print(text)
    LOG.write(text + "\n")


def run(name, plant, sp, gains, n=200, umin=0, umax=100, extra=()):
    rel_path = os.path.join("results", name + ".csv")
    path = os.path.join(ROOT, rel_path)
    kp, ki, kd = gains
    cmd = [EXE, "--plant", plant, "--sp", str(sp), "--kp", str(kp), "--ki", str(ki),
           "--kd", str(kd), "--n", str(n), "--umin", str(umin), "--umax", str(umax),
           "--csv", rel_path, "--quiet", "--no-plot", *extra]
    out = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, check=True).stdout
    with open(path, newline="") as f:
        rows = list(csv.DictReader(f))
    cols = {k: [float(r[k]) for r in rows] for k in ("t", "w", "y", "e", "u")}
    metrics = next((l for l in out.splitlines() if l.startswith("Overshoot")), "")
    return cols, metrics


def save(fig, name):
    fig.tight_layout()
    fig.savefig(os.path.join(IMG, name), dpi=140)
    plt.close(fig)


def fig_setpoints():
    for plant in FINAL:
        fig, ax = plt.subplots(2, 1, figsize=(12, 8.5), sharex=True,
                               gridspec_kw={"height_ratios": [2, 1.2]})
        for sp in SETPOINTS:
            d, m = run(f"{plant}_sp{sp}", plant, sp, FINAL[plant])
            log(f"setpoints | {plant} | w={sp} | {m}")
            line, = ax[0].plot(d["t"], d["y"], label=f"w = {sp}")
            ax[0].axhline(sp, color=line.get_color(), ls=":", lw=1)
            ax[1].plot(d["t"], d["u"], color=line.get_color(), label=f"w = {sp}")
        kp, ki, kd = FINAL[plant]
        ax[0].set_title(f"{TITLES[plant]}: Kp = {kp}, Ki = {ki}, Kd = {kd}")
        ax[0].set_ylabel(Y_TEMP_LABEL)
        ax[1].set_ylabel("u(t)")
        ax[1].set_xlabel("t, с")
        for a in ax:
            a.grid(alpha=0.3)
            a.legend()
        save(fig, f"fig_setpoints_{plant}.png")


def fig_zn():
    # Критическое усиление: П-регулятор без ограничения актуатора
    fig, ax = plt.subplots(figsize=(12, 6.5))
    for kp in (5.0, 6.47, 8.0):
        d, _ = run(f"zn_p_{kp}", "linear", 20, (kp, 0, 0), n=120, umin=-1e6, umax=1e6)
        ax.plot(d["t"], d["y"], marker=".", ms=4, lw=1.6, label=f"Kp = {kp}")
    ax.set_ylim(-20, 60)
    ax.set_title("Поиск критического Kp (линейная модель, w = 20)")
    ax.set_xlabel("t, с"); ax.set_ylabel("y(t)"); ax.grid(alpha=0.3); ax.legend()
    save(fig, "fig_zn_critical.png")

    fig, ax = plt.subplots(figsize=(12, 6.5))
    for label, g in (("Зиглер–Никольс (3.88 / 0.85 / 4.44)", (3.88, 0.85, 4.44)),
                     ("Итоговый подбор (1.5 / 0.15 / 3)", FINAL["linear"])):
        d, m = run(f"zn_cmp_{g[0]}", "linear", 20, g, n=120)
        log(f"zn | linear | {label} | {m}")
        ax.plot(d["t"], d["y"], label=label)
    ax.axhline(20, color="k", ls=":", lw=1)
    ax.set_title("Зиглер–Никольс и итоговый подбор (w = 20)")
    ax.set_xlabel("t, с"); ax.set_ylabel("y(t)"); ax.grid(alpha=0.3); ax.legend()
    save(fig, "fig_zn_compare.png")


STEPS = {
    "linear": [(1, 0, 0), (1, 0.05, 0), (1, 0.1, 0), (1, 0.2, 0), (1, 0.1, 1), (1.5, 0.15, 3)],
    "nonlinear": [(0.1, 0, 0), (0.1, 0.05, 0), (0.1, 0.1, 0), (0.1, 0.2, 0), (0.1, 0.3, 0),
                  (0.1, 0.2, 0.1)],
    "ode": [(1, 0, 0), (1, 0.05, 0), (1, 0.1, 0), (1, 0.2, 0), (1, 0.05, 0.2), (1, 0.05, 0.5)],
}


def fig_steps():
    for plant in STEPS:
        fig, ax = plt.subplots(figsize=(12, 6.8))
        for i, g in enumerate(STEPS[plant], 1):
            d, m = run(f"step{i}_{plant}", plant, 20, g, n=150)
            log(f"tuning | {plant} | step {i} | Kp/Ki/Kd={g} | {m}")
            ax.plot(d["t"], d["y"], label=f"шаг {i}: {g[0]} / {g[1]} / {g[2]}")
        ax.axhline(20, color="k", ls=":", lw=1)
        ax.set_title(f"Последовательный подбор: {TITLES[plant]}, w = 20")
        ax.set_xlabel("t, с"); ax.set_ylabel(Y_TEMP_LABEL); ax.grid(alpha=0.3)
        ax.legend(title="Kp / Ki / Kd")
        save(fig, f"fig_tuning_{plant}.png")


def fig_mode_b():
    for plant in FINAL:
        fig, ax = plt.subplots(figsize=(12, 6.2))
        for eps in (1.0, 0.1, 0.01):
            d, _ = run(f"modeB_{plant}_eps{eps}", plant, 20, FINAL[plant], n=0,
                       extra=("--mode", "B", "--eps", str(eps)))
            log(f"modeB | {plant} | eps={eps} | steps={len(d['t'])}")
            ax.plot(d["t"], d["y"], label=f"eps = {eps} ({len(d['t'])} шагов)")
        ax.axhline(20, color="k", ls=":", lw=1)
        ax.set_title(f"Режим Б: {TITLES[plant]}, w = 20")
        ax.set_xlabel("t, с"); ax.set_ylabel(Y_TEMP_LABEL); ax.grid(alpha=0.3); ax.legend()
        save(fig, f"fig_mode_b_{plant}.png")


if __name__ == "__main__":
    fig_setpoints()
    fig_zn()
    fig_steps()
    fig_mode_b()
    LOG.close()
    print("Графики сохранены в", IMG)
