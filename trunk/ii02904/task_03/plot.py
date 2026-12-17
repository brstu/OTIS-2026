import csv
import importlib.util
from pathlib import Path
import sys

base = Path(__file__).resolve().parent
doc_dir = base / "doc"
input_file = doc_dir / "results.csv"
output_file = doc_dir / "transition.png"

if importlib.util.find_spec("matplotlib") is None:
    print("Для построения графика установите matplotlib командой:")
    print("  python -m pip install -r requirements.txt")
    sys.exit(2)

if not input_file.is_file():
    print(f"Файл с результатами не найден: {input_file}")
    print("Сначала запустите программу и выполните симуляцию, затем повторите запуск батника.")
    sys.exit(3)

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt

time = []
output = []
control = []
setpoint = []

with input_file.open("r", encoding="utf-8", newline="") as stream:
    for row in csv.DictReader(stream):
        time.append(float(row["time"]))
        output.append(float(row["output"]))
        control.append(float(row["control"]))
        setpoint.append(float(row["setpoint"]))

if not time:
    print(f"В файле нет данных для построения графика: {input_file}")
    sys.exit(3)

figure, axes = plt.subplots(2, 1, figsize=(9, 7), sharex=True)
axes[0].plot(time, setpoint, "--", label="Заданное значение")
axes[0].plot(time, output, label="Выход объекта")
axes[0].set_ylabel("Температура")
axes[0].grid(True)
axes[0].legend()

axes[1].plot(time, control, color="tab:red", label="Управляющее воздействие")
axes[1].set_xlabel("Время")
axes[1].set_ylabel("u")
axes[1].grid(True)
axes[1].legend()

figure.tight_layout()
try:
    figure.savefig(output_file, dpi=180)
except OSError as error:
    print(f"Не удалось сохранить PNG в {output_file}: {error}")
    sys.exit(4)

if not output_file.is_file() or output_file.stat().st_size == 0:
    print(f"PNG не создан или пуст: {output_file}")
    sys.exit(4)

print(output_file)
