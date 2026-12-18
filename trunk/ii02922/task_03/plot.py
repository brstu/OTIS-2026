#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Построение графиков к отчёту ЛР3 (вариант 11, ii02922).

Скрипт читает результаты демонстрационного прогона C++-программы из
каталога ``results/`` и сохраняет рисунки в ``doc/img/``:

* ``plot_<slug>.png``          — переходные процессы y(t) и управление u(t)
                                 для двух заданий w;
* ``tuning_<slug>.png``        — трассировка пошагового подбора Kp, Ki, Kd;
* ``plot_criteria_model_1_1.png`` — сравнение критериев автонастройки.

Запуск::

    python plot.py
    python plot.py --results-dir results --out-dir doc/img
"""

from __future__ import annotations

import argparse
import csv
import sys
from collections import OrderedDict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")  # без графического окна: сохранение только в файл
import matplotlib.pyplot as plt  # noqa: E402

BASE_DIR = Path(__file__).resolve().parent
DEFAULT_RESULTS_DIR = BASE_DIR / "results"
DEFAULT_OUT_DIR = BASE_DIR / "doc" / "img"

COLORS = ["#1f77b4", "#d62728", "#2ca02c", "#9467bd"]
STAGE_COLORS = plt.get_cmap("tab10").colors


def read_csv(path: Path) -> list[dict[str, str]]:
    """Прочитать CSV с разделителем ';' в список словарей."""
    with path.open("r", encoding="utf-8-sig", newline="") as handle:
        reader = csv.DictReader(handle, delimiter=";")
        rows: list[dict[str, str]] = []
        for row in reader:
            if not row:
                continue
            # Пропускаем полностью пустые строки.
            if all((value is None or str(value).strip() == "")
                   for value in row.values()):
                continue
            rows.append(row)
        return rows


def to_float(value: str) -> float:
    """Преобразовать число из CSV (точка или запятая) во float."""
    return float(str(value).strip().replace(",", "."))


def value_tag(value: float) -> str:
    """Имя уставки в имени файла: 10.0 -> '10', 4.5 -> '4p5' (как в C++)."""
    text = f"{float(value):.2f}".rstrip("0").rstrip(".")
    return text.replace(".", "p")


def read_time_series(path: Path) -> dict[str, list[float]]:
    """Прочитать таблицу t;w;e;u;y в словарь колонок."""
    series: dict[str, list[float]] = {"t": [], "w": [], "e": [], "u": [], "y": []}
    with path.open("r", encoding="utf-8-sig", newline="") as handle:
        reader = csv.reader(handle, delimiter=";")
        next(reader, None)  # заголовок t;w;e;u;y
        for row in reader:
            if not row or len(row) < 5 or not row[0].strip():
                continue
            series["t"].append(to_float(row[0]))
            series["w"].append(to_float(row[1]))
            series["e"].append(to_float(row[2]))
            series["u"].append(to_float(row[3]))
            series["y"].append(to_float(row[4]))
    return series


def plot_model(slug: str, rows: list[dict[str, str]], results_dir: Path,
               out_dir: Path) -> Path:
    """График переходных процессов y(t) и управления u(t) для двух уставок."""
    plant_name = rows[0].get("plant", slug)
    kp = to_float(rows[0]["kp"])
    ki = to_float(rows[0]["ki"])
    kd = to_float(rows[0]["kd"])
    tuned_w = to_float(rows[0]["tuned_setpoint"])
    criterion = rows[0].get("criterion", "Balanced")

    fig, (ax_y, ax_u) = plt.subplots(
        2, 1, figsize=(10.5, 7.5), sharex=True, constrained_layout=True
    )

    annotation_lines = [
        f"Kp = {kp:g}, Ki = {ki:g}, Kd = {kd:g}",
    ]

    for index, row in enumerate(rows):
        w = to_float(row["setpoint"])
        color = COLORS[index % len(COLORS)]
        csv_path = results_dir / f"{slug}_w{value_tag(w)}.csv"
        if not csv_path.exists():
            raise FileNotFoundError(f"Не найден файл переходного процесса: {csv_path}")
        data = read_time_series(csv_path)

        is_tuned = abs(w - tuned_w) < 1e-9
        role = "настройка" if is_tuned else "проверка"
        label = f"w = {w:g} ({role})"

        # Допуск |e| <= epsilon вокруг задания.
        epsilon = 0.05
        ax_y.axhspan(w - epsilon, w + epsilon, color=color, alpha=0.07)
        ax_y.axhline(w, color=color, linestyle="--", linewidth=1.2, alpha=0.8)
        ax_y.plot(
            data["t"],
            data["y"],
            color=color,
            linewidth=1.9,
            marker="o",
            markersize=3,
            label=f"y(t), {label}",
        )
        ax_u.plot(
            data["t"],
            data["u"],
            color=color,
            linewidth=1.8,
            marker=".",
            markersize=4,
            label=f"u(t), w = {w:g}",
        )

        annotation_lines.append(
            f"w = {w:g} ({role}, автонастройка при w = {tuned_w:g}, {criterion}): "
            f"t_пп = {to_float(row['settling_step']):g}, "
            f"σ = {to_float(row['overshoot_percent']):.3f} %, "
            f"IAE = {to_float(row['iae']):.2f}"
        )

    # Строка заголовка вместо текстового блока внутри графика: аннотация
    # не перекрывает начальный участок кривых переходного процесса.
    ax_y.set_title(
        f"{plant_name}: переходные процессы при разных заданиях\n"
        + "\n".join(annotation_lines),
        fontsize=10.5,
    )
    ax_y.set_ylabel("Выход объекта y(t) и задание w")
    ax_y.grid(True, alpha=0.35)
    ax_y.legend(loc="lower right", fontsize=9)
    ax_y.margins(y=0.08)

    ax_u.set_xlabel("Номер шага t (шаг квантования Δt = 1)")
    ax_u.set_ylabel("Управление u(t)")
    ax_u.grid(True, alpha=0.35)
    ax_u.legend(loc="best", fontsize=9)

    all_t = [to_float(r["steps"]) for r in rows]
    if all_t:
        ax_u.set_xlim(left=0, right=max(all_t))

    out_path = out_dir / f"plot_{slug}.png"
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    return out_path


def plot_tuning(slug: str, results_dir: Path, out_dir: Path) -> Path | None:
    """График трассировки последовательного подбора коэффициентов."""
    csv_path = results_dir / f"tuning_{slug}.csv"
    if not csv_path.exists():
        return None
    rows = read_csv(csv_path)
    if not rows:
        return None

    fig, ax = plt.subplots(figsize=(10.5, 5.8), constrained_layout=True)

    stage_names: "OrderedDict[int, str]" = OrderedDict()
    for row in rows:
        stage_index = int(float(row["stage_index"]))
        stage_names.setdefault(stage_index, row["stage"])

    for stage_index, stage_name in stage_names.items():
        xs: list[int] = []
        ys: list[float] = []
        for position, row in enumerate(rows, start=1):
            if int(float(row["stage_index"])) != stage_index:
                continue
            xs.append(position)
            ys.append(max(to_float(row["cost"]), 1e-6))
        color = STAGE_COLORS[stage_index % len(STAGE_COLORS)]
        ax.scatter(
            xs,
            ys,
            s=20,
            color=color,
            alpha=0.6,
            label=f"{stage_index + 1}. {stage_name}",
            zorder=3,
        )

    # Отмечаем лучший вариант каждого этапа.
    for position, row in enumerate(rows, start=1):
        if str(row.get("best_in_stage", "0")).strip() != "1":
            continue
        cost = max(to_float(row["cost"]), 1e-6)
        stage_index = int(float(row["stage_index"]))
        color = STAGE_COLORS[stage_index % len(STAGE_COLORS)]
        ax.scatter(
            [position],
            [cost],
            s=170,
            marker="*",
            color=color,
            edgecolor="black",
            linewidth=0.7,
            zorder=5,
        )
        ax.annotate(
            f"{row['stage']} = {to_float(row['value']):g}",
            xy=(position, cost),
            xytext=(8, 12 if stage_index % 2 == 0 else -20),
            textcoords="offset points",
            fontsize=8.5,
            bbox={"boxstyle": "round,pad=0.2", "facecolor": "white",
                  "alpha": 0.85, "edgecolor": "#bbbbbb"},
        )

    costs = [max(to_float(row["cost"]), 1e-6) for row in rows]
    ax.set_yscale("log")
    ax.set_ylim(min(costs) * 0.4, max(costs) * 2.2)
    ax.set_xlabel("Номер проверенного варианта коэффициентов")
    ax.set_ylabel("Критериальная функция J (логарифмическая шкала)")
    ax.set_title(
        f"Последовательный подбор коэффициентов: {slug}\n"
        "точки — все проверенные варианты, ★ — лучший вариант этапа"
    )
    ax.grid(True, which="both", alpha=0.3)
    ax.legend(loc="upper left", fontsize=8, ncol=2)

    out_path = out_dir / f"tuning_{slug}.png"
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    return out_path


def plot_criteria(results_dir: Path, out_dir: Path) -> Path | None:
    """Столбчатое сравнение критериев автонастройки для Model 1.1."""
    csv_path = results_dir / "criteria_model_1_1.csv"
    if not csv_path.exists():
        return None
    rows = read_csv(csv_path)
    if not rows:
        return None

    names = [row["criterion"] for row in rows]
    russian = {
        "Balanced": "Balanced\n(баланс)",
        "Fast": "Fast\n(быстродействие)",
        "Accurate": "Accurate\n(точность)",
        "Smooth": "Smooth\n(гладкость)",
    }
    labels = [russian.get(name, name) for name in names]
    kp = [to_float(row["kp"]) for row in rows]
    ki = [to_float(row["ki"]) for row in rows]
    kd = [to_float(row["kd"]) for row in rows]
    settling = [to_float(row["settling_step"]) for row in rows]
    overshoot = [to_float(row["overshoot_percent"]) for row in rows]
    iae = [to_float(row["iae"]) for row in rows]

    fig, (ax_gains, ax_quality) = plt.subplots(
        2, 1, figsize=(10.5, 7.5), constrained_layout=True
    )

    x = list(range(len(rows)))
    width = 0.25
    ax_gains.bar([i - width for i in x], kp, width, label="Kp", color="#1f77b4")
    ax_gains.bar(x, ki, width, label="Ki", color="#ff7f0e")
    ax_gains.bar([i + width for i in x], kd, width, label="Kd", color="#2ca02c")
    for i in x:
        ax_gains.text(i - width, kp[i] + 0.01, f"{kp[i]:g}", ha="center", fontsize=8)
        ax_gains.text(i, ki[i] + 0.01, f"{ki[i]:g}", ha="center", fontsize=8)
        ax_gains.text(i + width, kd[i] + 0.01, f"{kd[i]:g}", ha="center", fontsize=8)
    ax_gains.set_xticks(x, labels)
    ax_gains.set_ylim(0, max(max(kp), max(ki), max(kd)) * 1.15)
    ax_gains.set_ylabel("Коэффициенты регулятора")
    ax_gains.set_title("Сравнение критериев автонастройки (Model 1.1, w = 10)")
    ax_gains.grid(True, axis="y", alpha=0.3)
    ax_gains.legend(loc="upper right", fontsize=9)

    bars = ax_quality.bar(x, settling, width=0.45, color="#4c72b0",
                          label="Время переходного процесса t_пп, шагов")
    for i, bar in enumerate(bars):
        ax_quality.text(
            bar.get_x() + bar.get_width() / 2.0,
            bar.get_height() + 0.08,
            f"t_пп = {settling[i]:g}\nIAE = {iae[i]:.2f}",
            ha="center",
            va="bottom",
            fontsize=8,
        )
    ax_quality.set_xticks(x, labels)
    ax_quality.set_ylabel("t_пп, шагов")
    ax_quality.set_ylim(0, max(settling) * 1.45 + 0.5)
    ax_quality.grid(True, axis="y", alpha=0.3)

    ax_over = ax_quality.twinx()
    ax_over.plot(x, overshoot, color="#d62728", marker="o", linewidth=1.8,
                 label="Перерегулирование σ, %")
    for i, value in enumerate(overshoot):
        ax_over.annotate(f"{value:.3f} %", xy=(i, value), xytext=(0, 8),
                         textcoords="offset points", ha="center", color="#d62728",
                         fontsize=8)
    ax_over.set_ylabel("Перерегулирование σ, %", color="#d62728")
    ax_over.tick_params(axis="y", labelcolor="#d62728")
    ax_over.set_ylim(0, max(max(overshoot) * 2.6, 0.05))

    handles_1, labels_1 = ax_quality.get_legend_handles_labels()
    handles_2, labels_2 = ax_over.get_legend_handles_labels()
    ax_quality.legend(handles_1 + handles_2, labels_1 + labels_2, loc="upper left",
                      fontsize=8.5)

    out_path = out_dir / "plot_criteria_model_1_1.png"
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    return out_path


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")

    parser = argparse.ArgumentParser(description="Построение графиков ЛР3")
    parser.add_argument("--results-dir", default=str(DEFAULT_RESULTS_DIR),
                        help="каталог с CSV-результатами (по умолчанию results)")
    parser.add_argument("--out-dir", default=str(DEFAULT_OUT_DIR),
                        help="каталог для PNG-рисунков (по умолчанию doc/img)")
    args = parser.parse_args()

    results_dir = Path(args.results_dir)
    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    summary_path = results_dir / "summary.csv"
    if not summary_path.exists():
        print(f"[plot.py] Ошибка: не найден {summary_path}. "
              "Сначала запустите otis_lab3_ii02922 --demo.", file=sys.stderr)
        return 1

    summary = read_csv(summary_path)
    grouped: "OrderedDict[str, list[dict[str, str]]]" = OrderedDict()
    for row in summary:
        grouped.setdefault(row["slug"], []).append(row)

    created: list[Path] = []
    for slug, rows in grouped.items():
        created.append(plot_model(slug, rows, results_dir, out_dir))
        tuning_path = plot_tuning(slug, results_dir, out_dir)
        if tuning_path is not None:
            created.append(tuning_path)

    criteria_path = plot_criteria(results_dir, out_dir)
    if criteria_path is not None:
        created.append(criteria_path)

    for path in created:
        print(f"[plot.py] Сохранён график: {path}")
    print(f"[plot.py] Готово: {len(created)} график(ов) в {out_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
