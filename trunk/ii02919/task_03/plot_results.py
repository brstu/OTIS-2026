python
import csv
import matplotlib.pyplot as plt

t, y, u, w = [], [], [], []
with open("result.csv") as f:
    r = csv.DictReader(f)
    for row in r:
        t.append(float(row["time"]))
        y.append(float(row["output"]))
        u.append(float(row["control"]))
        w.append(float(row["setpoint"]))

plt.figure(figsize=(9, 5))
plt.plot(t, w, "g--", label="setpoint w")
plt.plot(t, y, "b-", label="output y")
plt.plot(t, u, "r-", label="control u")
plt.xlabel("time")
plt.ylabel("value")
plt.legend()
plt.grid(True)
plt.tight_layout()
plt.savefig("doc/images/plot.png", dpi=150)
plt.show()
10. CMakeLists.txt (в task_03)
