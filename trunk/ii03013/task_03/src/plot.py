import csv
import sys
from pathlib import Path
import matplotlib.pyplot as plt


def load_csv(csv_path: Path):
    time_vals, setpoint_vals, output_vals, error_vals = [], [], [], []
    with csv_path.open("r", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            time_vals.append(float(row["time"]))
            setpoint_vals.append(float(row["setpoint"]))
            output_vals.append(float(row["output"]))
            error_vals.append(float(row["error"]))
    return time_vals, setpoint_vals, output_vals, error_vals


def main():
    if len(sys.argv) < 2:
        sys.exit(1)

    csv_path = Path(sys.argv[1])
    show_plot = "--show" in sys.argv
    out_path = csv_path.with_suffix(".png")
    if "--out" in sys.argv:
        idx = sys.argv.index("--out")
        if idx + 1 < len(sys.argv):
            out_path = Path(sys.argv[idx + 1])

    t, w, y, e = load_csv(csv_path)

    fig, ax = plt.subplots(figsize=(10, 5.5))
    ax.plot(t, w, "--", linewidth=2.0, color="#d62728", label="Уставка w(t)")
    ax.plot(t, y, linewidth=2.3, color="#1f77b4", label="Выход объекта y(t)")
    ax.plot(t, e, "-.", linewidth=2.0, color="#2ca02c", label="Ошибка e(t) = w(t) - y(t)")
    ax.axhline(0.0, color="black", linewidth=0.9, alpha=0.45)

    ax.set_xlabel("Время t, с")
    ax.set_ylabel("Значение (температура / ошибка)")
    ax.set_title("Переходный процесс и ошибка регулирования в единой системе координат")
    ax.grid(True, linestyle=":", alpha=0.7)
    ax.legend(loc="best")

    plt.tight_layout()
    fig.savefig(out_path, dpi=150)
    if show_plot:
        plt.show()


if __name__ == "__main__":
    main()