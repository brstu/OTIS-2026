
import csv
import matplotlib.pyplot as plt

# Чтение результатов моделирования
time = []
setpoint = []
output = []
error = []

with open("results.csv", "r", encoding="utf-8") as file:
    reader = csv.DictReader(file)

    for row in reader:
        time.append(float(row["Time"]))
        setpoint.append(float(row["Setpoint"]))
        output.append(float(row["Output"]))
        error.append(float(row["Error"]))

if not time:
    raise ValueError("Файл results.csv не содержит результатов")

# График переходного процесса
plt.figure(figsize=(10, 6))

plt.plot(time, output, label="Выход модели", linewidth=2)
plt.plot(time, setpoint, "--", label="Заданное значение")

plt.title("Переходный процесс системы управления")
plt.xlabel("Время, с")
plt.ylabel("Выходное значение")

plt.grid(True)
plt.legend()
plt.tight_layout()

plt.savefig("transition_process.png", dpi=300)
plt.show()

# График ошибки
plt.figure(figsize=(10, 6))

plt.plot(time, error, label="Ошибка регулирования", linewidth=2)
plt.axhline(0, linestyle="--", label="Нулевая ошибка")

plt.title("Изменение ошибки регулирования")
plt.xlabel("Время, с")
plt.ylabel("Ошибка")

plt.grid(True)
plt.legend()
plt.tight_layout()

plt.savefig("error_graph.png", dpi=300)
plt.show()

print("Графики успешно сохранены:")
print("transition_process.png")
print("error_graph.png")
