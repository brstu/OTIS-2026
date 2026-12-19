import csv
from pathlib import Path
import matplotlib.pyplot as plt

csv_path = Path("result.csv")
if not csv_path.exists():
    csv_path = Path(__file__).resolve().parent / "result.csv"

x_vals = []
u_vals = []
y_vals = []
sp_vals = []

with csv_path.open("r", encoding="utf-8", newline="") as f:
    reader = csv.DictReader(f)
    fieldnames = reader.fieldnames or []
    x_key = "tau" if "tau" in fieldnames else "step"

    for row in reader:
        x_vals.append(float(row[x_key]))
        u_vals.append(float(row["u"]))
        y_vals.append(float(row["y"]))
        if "setpoint" in fieldnames and row["setpoint"] != "":
            sp_vals.append(float(row["setpoint"]))

plt.figure(figsize=(8, 5))
if sp_vals:
    plt.plot(x_vals, sp_vals, "--", label="setpoint")
plt.plot(x_vals, y_vals, label="y")
plt.plot(x_vals, u_vals, "-.", label="u")
plt.xlabel(x_key)
plt.ylabel("value")
plt.title("Simulation Result")
plt.grid(True)
plt.legend()
plt.tight_layout()

out_img = csv_path.with_name("result.png")
plt.savefig(out_img, dpi=150)
plt.show()
