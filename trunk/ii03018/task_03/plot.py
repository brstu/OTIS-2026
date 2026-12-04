import csv
import matplotlib.pyplot as plt

t_vals = []
w_vals = []
e_vals = []
u_vals = []
y_vals = []

with open("pid_result.csv", mode="r", encoding="utf-8") as file:
    reader = csv.reader(file, delimiter=";")
    next(reader, None)
    for row in reader:
        if row:
            t_vals.append(float(row[0]))
            w_vals.append(float(row[1]))
            e_vals.append(float(row[2]))
            u_vals.append(float(row[3]))
            y_vals.append(float(row[4]))

fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 7), sharex=True)

ax1.plot(t_vals, w_vals, "r--", linewidth=2.0, label="Уставка w(t)")
ax1.plot(t_vals, y_vals, "b-", linewidth=2.0, label="Выход объекта y(t)")
ax1.set_ylabel("Выходная величина y", fontsize=11)
ax1.set_title("Переходные процессы в замкнутой САУ", fontsize=13, fontweight="bold")
ax1.legend(loc="lower right")
ax1.grid(True, linestyle=":", alpha=0.7)

ax2.plot(t_vals, u_vals, "g-", linewidth=1.8, label="Управляющее воздействие u(t)")
ax2.set_xlabel("Время t, с", fontsize=11)
ax2.set_ylabel("Сигнал управления u", fontsize=11)
ax2.legend(loc="upper right")
ax2.grid(True, linestyle=":", alpha=0.7)

plt.tight_layout()

plt.savefig("doc/graph.png", dpi=300)
plt.savefig("graph.png", dpi=300)

plt.show()
