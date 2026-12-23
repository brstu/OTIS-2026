import argparse
import csv
import os
import subprocess
import sys
import matplotlib.pyplot as plt


def load_trajectory(csv_file):
    t_vals, w_vals, y_vals, u_vals = [], [], [], []
    plant_label = "Plant"
    with open(csv_file, "r", encoding="utf-8") as stream:
        reader = csv.DictReader(stream)
        for row in reader:
            t_vals.append(float(row["time"]))
            w_vals.append(float(row["setpoint"]))
            y_vals.append(float(row["temperature"]))
            u_vals.append(float(row["control"]))
            if row.get("model_name"):
                plant_label = row["model_name"]
    return t_vals, w_vals, y_vals, u_vals, plant_label


def draw_single(csv_file, png_path, show_window=False):
    if not os.path.exists(csv_file):
        print("CSV не найден:", csv_file)
        sys.exit(1)
    t_vals, w_vals, y_vals, u_vals, label = load_trajectory(csv_file)
    if not t_vals:
        print("CSV пуст:", csv_file)
        sys.exit(1)

    fig, (ax_y, ax_u) = plt.subplots(2, 1, figsize=(10, 7), sharex=True)
    ax_y.plot(t_vals, w_vals, linestyle="--", color="black", linewidth=1.4, label="Задание w(t)")
    ax_y.plot(t_vals, y_vals, linewidth=2.0, label=f"Температура y(t) [{label}]")
    ax_y.set_title("Переходный процесс замкнутой системы с ПИД-регулятором")
    ax_y.set_ylabel("Температура")
    ax_y.grid(True, alpha=0.35)
    ax_y.legend()

    ax_u.plot(t_vals, u_vals, color="tab:orange", linewidth=1.8, label="Управление u(t)")
    ax_u.set_xlabel("Время t")
    ax_u.set_ylabel("Сигнал u(t)")
    ax_u.grid(True, alpha=0.35)
    ax_u.legend()

    fig.tight_layout()
    fig.savefig(png_path, dpi=150)
    print("График сохранён:", png_path)
    if show_window:
        plt.show()
    plt.close(fig)


def run_batch_sim(exe_path, plant_id, limit, target, kp, ki, kd, csv_path):
    cmd = [
        exe_path, "--quiet",
        "--plant", str(plant_id),
        "--stop-mode", "1",
        "--limit", str(limit),
        "--target", str(target),
        "--kp", str(kp),
        "--ki", str(ki),
        "--kd", str(kd),
        "--out", csv_path,
    ]
    subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
    return load_trajectory(csv_path)


def generate_tuning_plot(exe_path, img_dir, tmp_dir):
    variants = [
        ("P (Kp=0.8, Ki=0, Kd=0)", 0.8, 0.0, 0.0, "--"),
        ("PI (Kp=0.8, Ki=0.35, Kd=0)", 0.8, 0.35, 0.0, "-."),
        ("PID (Kp=0.8, Ki=0.35, Kd=0.05)", 0.8, 0.35, 0.05, "-"),
    ]
    fig, (ax_y, ax_u) = plt.subplots(2, 1, figsize=(9, 7), sharex=True)
    for name, kp, ki, kd, style in variants:
        csv_p = os.path.join(tmp_dir, f"m16_tune_{kp}_{ki}_{kd}.csv")
        t_vals, _, y_vals, u_vals, _ = run_batch_sim(exe_path, 1, 50, 20.0, kp, ki, kd, csv_p)
        ax_y.plot(t_vals, y_vals, linestyle=style, linewidth=2.0, label=name)
        ax_u.plot(t_vals, u_vals, linestyle=style, linewidth=1.6, label=name)

    ax_y.axhline(20.0, color="black", linestyle=":", linewidth=1.2, label="Setpoint w = 20.0")
    ax_y.set_title("Model 1.6: Sequential PID Tuning (P -> PI -> PID)")
    ax_y.set_ylabel("Temperature y(t)")
    ax_y.grid(True, alpha=0.35)
    ax_y.legend()

    ax_u.set_xlabel("Time t")
    ax_u.set_ylabel("Control u(t)")
    ax_u.grid(True, alpha=0.35)
    ax_u.legend()

    fig.tight_layout()
    fig.savefig(os.path.join(img_dir, "tuning_1_6.png"), dpi=150)
    plt.close(fig)


def generate_setpoint_plot(exe_path, plant_id, title, targets, limit, kp, ki, kd, png_name, img_dir, tmp_dir):
    fig, (ax_y, ax_u) = plt.subplots(2, 1, figsize=(9, 7), sharex=True)
    for w in targets:
        csv_p = os.path.join(tmp_dir, f"p{plant_id}_w{w}.csv")
        t_vals, _, y_vals, u_vals, _ = run_batch_sim(exe_path, plant_id, limit, w, kp, ki, kd, csv_p)
        line = ax_y.plot(t_vals, y_vals, linewidth=2.0, label=f"y(t), w={w}")
        ax_y.axhline(w, color=line[0].get_color(), linestyle=":", alpha=0.6)
        ax_u.plot(t_vals, u_vals, linewidth=1.6, label=f"u(t), w={w}")

    ax_y.set_title(title)
    ax_y.set_ylabel("Temperature y(t)")
    ax_y.grid(True, alpha=0.35)
    ax_y.legend()

    ax_u.set_xlabel("Time t")
    ax_u.set_ylabel("Control u(t)")
    ax_u.grid(True, alpha=0.35)
    ax_u.legend()

    fig.tight_layout()
    fig.savefig(os.path.join(img_dir, png_name), dpi=150)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description="Visualize PID simulation results")
    parser.add_argument("--csv", help="Single CSV file to plot")
    parser.add_argument("--show", action="store_true", help="Show matplotlib window")
    args = parser.parse_args()

    root_dir = os.path.dirname(os.path.abspath(__file__))
    img_dir = os.path.join(root_dir, "doc", "img")
    os.makedirs(img_dir, exist_ok=True)

    if args.csv:
        png_out = os.path.join(os.path.dirname(os.path.abspath(args.csv)), "pid_plot.png")
        draw_single(args.csv, png_out, show_window=args.show)
        return

    tmp_dir = os.path.join(root_dir, "build", "plot_cache")
    os.makedirs(tmp_dir, exist_ok=True)
    exe_path = os.path.join(root_dir, "build", "src", "ii03023_task_03_app.exe")
    if not os.path.exists(exe_path):
        exe_path = os.path.join(root_dir, "build", "src", "ii03023_task_03_app")

    generate_tuning_plot(exe_path, img_dir, tmp_dir)
    generate_setpoint_plot(exe_path, 1, "Model 1.6 (Linear 3rd-Order): Setpoint Tracking", [10.0, 20.0, 35.0], 50, 0.8, 0.35, 0.05, "plant_1_6_setpoints.png", img_dir, tmp_dir)
    generate_setpoint_plot(exe_path, 2, "Model 2.10 (Nonlinear tanh): Setpoint Tracking", [0.8, 1.2, 1.6], 50, 1.1, 0.45, 0.05, "plant_2_10_setpoints.png", img_dir, tmp_dir)
    generate_setpoint_plot(exe_path, 3, "Model 3.4 (Quadratic Decay): Setpoint Tracking", [10.0, 20.0, 30.0], 50, 0.45, 0.25, 0.02, "plant_3_4_setpoints.png", img_dir, tmp_dir)
    print("Report plots saved to", img_dir)


if __name__ == "__main__":
    main()
