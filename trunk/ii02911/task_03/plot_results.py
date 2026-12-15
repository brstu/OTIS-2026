
import csv
import sys
import matplotlib.pyplot as plt

if len(sys.argv) < 3:
    print("Не указаны файлы результатов.")
    sys.exit(1)

csv_file = sys.argv[1]
image_file = sys.argv[2]

with open(csv_file, "r", encoding="utf-8") as file:
    data = list(csv.DictReader(file))

if not data:
    print("Нет данных для построения графика.")
    sys.exit(1)

time = [float(row["time"]) for row in data]
setpoint = [float(row["setpoint"]) for row in data]
output = [float(row["output"]) for row in data]
control = [float(row["input"]) for row in data]
error = [float(row["error"]) for row in data]

fig, axes = plt.subplots(3, 1, figsize=(10, 9))

axes[0].plot(time, setpoint, label="Заданное значение")
axes[0].plot(time, output, label="Выход модели")
axes[0].set_title("Переходный процесс")
axes[0].set_ylabel("y")
axes[0].legend()
axes[0].grid()

axes[1].plot(time, control, label="Управляющий сигнал")
axes[1].set_title("Управление")
axes[1].set_ylabel("u")
axes[1].legend()
axes[1].grid()

axes[2].plot(time, error, label="Ошибка регулирования")
axes[2].set_title("Ошибка")
axes[2].set_xlabel("Время")
axes[2].set_ylabel("e")
axes[2].legend()
axes[2].grid()

fig.tight_layout()
plt.savefig(image_file, dpi=160)

print("График сохранён:", image_file)

plt.show()
