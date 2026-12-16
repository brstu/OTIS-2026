"""Построить график по одному или нескольким CSV симулятора."""
import argparse
import csv
from pathlib import Path

import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+", type=Path)
    parser.add_argument("-o", "--output", type=Path, default=Path("response.png"))
    args = parser.parse_args()
    fig, axes = plt.subplots(2, 1, figsize=(9, 6), sharex=True, constrained_layout=True)
    for path in args.files:
        with path.open(encoding="utf-8") as stream:
            rows = list(csv.DictReader(stream))
        time = [float(row["time"]) for row in rows]
        line, = axes[0].plot(time, [float(row["temperature"]) for row in rows], label=path.stem)
        axes[0].axhline(float(rows[0]["target"]), ls=":", color=line.get_color())
        axes[1].step(time, [float(row["applied"]) for row in rows], where="pre", color=line.get_color())
    axes[0].set_ylabel("Температура, °C")
    axes[0].legend()
    axes[1].set_ylabel("Команда нагревателя")
    axes[1].set_xlabel("Время, с")
    for axis in axes:
        axis.grid(alpha=0.25)
    fig.savefig(args.output, dpi=150)


if __name__ == "__main__":
    main()
