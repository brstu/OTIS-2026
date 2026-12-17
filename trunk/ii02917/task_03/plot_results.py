import csv
import sys
from pathlib import Path
import matplotlib.pyplot as plt


def load_rows(csv_path: Path):
    with csv_path.open("r", encoding="utf-8-sig", newline="") as f:
        sample = f.read(1024)
        f.seek(0)
        delimiter = ";" if sample.count(";") >= sample.count(",") else ","
        reader = csv.DictReader(f, delimiter=delimiter)

        t_vals, w_vals, y_vals, u_vals, e_vals = [], [], [], [], []
        for idx, row in enumerate(reader):
            norm = {k.strip().lower(): v.strip() for k, v in row.items() if k}
            t_raw = norm.get("time") or norm.get("t") or norm.get("step") or str(idx)
            w_raw = norm.get("w") or norm.get("target") or "0"
            y_raw = norm.get("y") or norm.get("output") or "0"
            u_raw = norm.get("u") or norm.get("control") or "0"
            e_raw = norm.get("e") or norm.get("error")

            t_val = float(t_raw)
            w_val = float(w_raw)
            y_val = float(y_raw)
            u_val = float(u_raw)
            e_val = float(e_raw) if e_raw not in (None, "") else (w_val - y_val)

            t_vals.append(t_val)
            w_vals.append(w_val)
            y_vals.append(y_val)
            u_vals.append(u_val)
            e_vals.append(e_val)

    return t_vals, w_vals, y_vals, u_vals, e_vals


def main():
    if len(sys.argv) < 2:
        print("Usage: python plot_results.py <path_to_csv> [output_png]")
        sys.exit(1)

    csv_path = Path(sys.argv[1])
    out_png = Path(sys.argv[2]) if len(sys.argv) >= 3 else csv_path.with_name("result_plot.png")

    if not csv_path.exists():
        print(f"[ERROR] CSV not found: {csv_path}")
        sys.exit(1)

    t, w, y, u, e = load_rows(csv_path)
    if not t:
        print("[ERROR] CSV has no data rows.")
        sys.exit(1)

    plt.figure(figsize=(9, 5.5))
    plt.plot(t, w, "--", linewidth=1.8, label="Target (w)")
    plt.plot(t, y, linewidth=2.2, label="Output (y)")
    plt.plot(t, u, linewidth=1.8, label="Control (u)")
    plt.plot(t, e, linewidth=1.8, label="Error (e)")

    plt.title("Transient Response: Target, Output, Control, Error")
    plt.xlabel("Time (s) / Step")
    plt.ylabel("Value")
    plt.grid(True, linestyle=":", alpha=0.7)
    plt.legend()
    plt.tight_layout()

    out_png.parent.mkdir(parents=True, exist_ok=True)
    plt.savefig(out_png, dpi=150)
    print(f"[OK] Saved plot: {out_png}")
    plt.show()


if __name__ == "__main__":
    main()