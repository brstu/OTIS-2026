"""Визуализация переходных процессов (ЛР №3).

Использование:
  python plot.py single  файл.csv [выход.png] [--show]
      график одного запуска: y(τ), w и u(τ)
  python plot.py compare выход.png "Заголовок" файл1.csv=подпись1 файл2.csv=подпись2 ...
      наложение кривых y(τ) нескольких запусков на одном графике

CSV имеет столбцы: tau,w,y,e,u (создаёт pid_sim).
"""
import csv
import os
import subprocess
import sys

import matplotlib

if "--show" not in sys.argv:
    matplotlib.use("Agg")   # только сохранение в файл, без окна
import matplotlib.pyplot as plt


def read_csv(path):
    tau, w, y, u = [], [], [], []
    with open(path, encoding="utf-8") as fh:
        for row in csv.DictReader(fh):
            tau.append(int(row["tau"]))
            w.append(float(row["w"]))
            y.append(float(row["y"]))
            u.append(float(row["u"]))
    return tau, w, y, u


def open_image(path):
    """Открыть картинку программой просмотра по умолчанию."""
    try:
        if sys.platform == "win32":
            os.startfile(os.path.abspath(path))
        else:
            opener = "open" if sys.platform == "darwin" else "xdg-open"
            subprocess.Popen([opener, path])
    except OSError as err:
        print("Не удалось открыть изображение:", err)


def plot_single(path, out):
    tau, w, y, u = read_csv(path)
    title = os.path.splitext(os.path.basename(path))[0]
    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(9, 6), sharex=True,
                                   gridspec_kw={"height_ratios": [2, 1]})
    ax1.plot(tau, y, "-", lw=2, color="tab:blue", label="y(τ)")
    ax1.plot(tau, w, "--", color="tab:green", label="w (задание)")
    ax1.set_ylabel("Температура")
    ax1.set_title(title)
    ax1.grid(True)
    ax1.legend()
    ax2.step(tau, u, where="post", color="tab:red", label="u(τ)")
    ax2.set_xlabel("τ, такты")
    ax2.set_ylabel("u")
    ax2.grid(True)
    ax2.legend()
    fig.tight_layout()
    fig.savefig(out, dpi=110)
    print("График сохранён:", out)
    if "--show" in sys.argv:
        if matplotlib.get_backend().lower() == "agg":
            open_image(out)   # окно недоступно: открыть сохранённый PNG
        else:
            print("Закройте окно графика, чтобы продолжить.", flush=True)
            plt.show()
    plt.close(fig)


def plot_compare(out, title, items):
    fig, ax = plt.subplots(figsize=(9, 5))
    for i, item in enumerate(items):
        path, _, label = item.partition("=")
        tau, w, y, _u = read_csv(path)
        ax.plot(tau, y, lw=2, label=label or os.path.basename(path), color=f"C{i}")
        ax.axhline(w[0], ls="--", lw=1, color=f"C{i}", alpha=.5)
    ax.set_title(title)
    ax.set_xlabel("τ, такты")
    ax.set_ylabel("y(τ)")
    ax.grid(True)
    ax.legend()
    fig.tight_layout()
    fig.savefig(out, dpi=110)
    print("График сохранён:", out)
    plt.close(fig)


def main():
    args = [a for a in sys.argv[1:] if a != "--show"]
    if len(args) >= 2 and args[0] == "single":
        out = args[2] if len(args) > 2 else os.path.splitext(args[1])[0] + ".png"
        plot_single(args[1], out)
    elif len(args) >= 4 and args[0] == "compare":
        plot_compare(args[1], args[2], args[3:])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
