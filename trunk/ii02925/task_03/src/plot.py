import csv
import os
import matplotlib.pyplot as plt

DEFAULT_CSV = "pid_results.csv"
DEFAULT_PNG = "pid_plot.png"
DEFAULT_TITLE = "PID Control Transient Response"


def plot_pid_results():
    if not os.path.exists(DEFAULT_CSV):
        print(f"Error: file '{DEFAULT_CSV}' not found. Run the C++ program first.")
        return

    steps = []
    setpoints = []
    y_values = []
    errors = []
    controls = []

    with open(DEFAULT_CSV, mode="r", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            steps.append(int(row["step"]))
            setpoints.append(float(row["setpoint"]))
            y_values.append(float(row["y_after"]))
            errors.append(float(row["error"]))
            controls.append(float(row["control_u"]))

    if not steps:
        print("Error: CSV file contains no data rows.")
        return

    _, (ax1, ax2) = plt.subplots(2, 1, figsize=(9, 6.5), sharex=True)

    ax1.plot(steps, setpoints, label="Setpoint w(τ)", linestyle="--", color="black", linewidth=1.5)
    ax1.plot(steps, y_values, label="Plant Output y(τ)", color="tab:blue", linewidth=2.0)
    ax1.set_title(DEFAULT_TITLE)
    ax1.set_ylabel("Temperature y(τ)")
    ax1.grid(True, linestyle=":", alpha=0.7)
    ax1.legend(loc="best")

    ax2.plot(steps, controls, label="Control Signal u(τ)", color="tab:red", linewidth=1.8)
    ax2.plot(steps, errors, label="Error e(τ)", linestyle="--", color="tab:green", linewidth=1.3)
    ax2.set_xlabel("Discrete Step (τ)")
    ax2.set_ylabel("u(τ) / e(τ)")
    ax2.grid(True, linestyle=":", alpha=0.7)
    ax2.legend(loc="best")

    plt.tight_layout()
    plt.savefig(DEFAULT_PNG, dpi=150)
    print(f"Plot saved to {DEFAULT_PNG}")
    plt.show()


if __name__ == "__main__":
    plot_pid_results()