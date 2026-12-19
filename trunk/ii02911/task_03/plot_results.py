
import csv
import sys
from pathlib import Path
import matplotlib.pyplot as plt


BASE_DIR = Path(__file__).resolve().parent


def get_safe_path(filename):
    path = (BASE_DIR / filename).resolve()

    if not path.is_relative_to(BASE_DIR):
        raise ValueError("Недопустимый путь к файлу.")

    return path


if len(sys.argv) < 3:
    print("Не указаны файлы результатов.")
    sys.exit(1)

try:
    csv_file = get_safe_path(sys.argv[1])
    image_file = get_safe_path(sys.argv[2])
except (ValueError, OSError):
    print("Указан недопустимый путь.")
    sys.exit(1)

if not csv_file.is_file():
    print("Файл результатов не найден.")
    sys.exit(1)

try:
    with open(csv_file, "r", encoding="utf-8") as file:
        data = list(csv.DictReader(file))
except (OSError, csv.Error):
    print("Ошибка чтения файла результатов.")
    sys.exit(1)

if not data:
    print("Нет данных для построения графика.")
    sys.exit(1)

try:
    time = [float(row["time"]) for row in data]
    setpoint = [float(row["setpoint"]) for row in data]
    output = [float(row["output"]) for row in data]
    control = [float(row["input"]) for row in data]
    error = [float(row["error"]) for row in data]
except (KeyError, ValueError, TypeError):
    print("Некорректные данные в CSV.")
    sys.exit(1)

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

try:
    fig.savefig(image_file, dpi=160)
except OSError:
    print("Не удалось сохранить график.")
    sys.exit(1)

print("График сохранён:", image_file.name)

plt.show()
