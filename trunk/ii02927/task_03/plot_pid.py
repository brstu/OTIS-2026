import os
import sys
import pandas as pd
import matplotlib.pyplot as plt

def main():
    csv_path = sys.argv[1] if len(sys.argv) > 1 else "result_task3.csv"

    if not os.path.exists(csv_path):
        print("[ERROR] File not found:", csv_path)
        sys.exit(1)

    df = pd.read_csv(csv_path)
    if df.empty:
        print("[ERROR] CSV file is empty.")
        sys.exit(1)

    out_dir = os.path.join("doc", "screenshots")
    os.makedirs(out_dir, exist_ok=True)
    out_path = os.path.join(out_dir, "pid_plot.png")

    plt.figure(figsize=(10, 6))

    if 'setpoint' in df.columns:
        plt.plot(df['tau'], df['setpoint'], label='Setpoint w(t)', linestyle='--', color='green')
    if 'y' in df.columns:
        plt.plot(df['tau'], df['y'], label='Output y(t)', marker='o', markersize=3, color='blue')
    if 'u' in df.columns:
        plt.plot(df['tau'], df['u'], label='Control u(t)', alpha=0.7, color='red')

    plt.title('PID Closed-Loop Simulation')
    plt.xlabel('Step (tau)')
    plt.ylabel('Value')
    plt.grid(True)
    plt.legend()
    plt.tight_layout()

    plt.savefig(out_path, dpi=150)
    print("[OK] Plot saved to", out_path)
    plt.show()

if __name__ == "__main__":
    main()