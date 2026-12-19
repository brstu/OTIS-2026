import pandas as pd
import matplotlib.pyplot as plt

FILE_PATH = 'results.csv'
df = pd.read_csv(FILE_PATH, sep=';')

fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(12, 10))

ax1.plot(df['tau'], df['w(tau)'], label='w(tau) - Задание',
         color='green', linestyle='--', linewidth=2)
ax1.plot(df['tau'], df['y(tau)'], label='y(tau) - Выход',
         color='blue', linewidth=2)
ax1.set_title('Переходный процесс ПИД-регулятора', fontsize=14, pad=10)
ax1.set_xlabel('tau (время)', fontsize=12)
ax1.set_ylabel('Значение', fontsize=12)
ax1.grid(True, linestyle='--', alpha=0.6)
ax1.legend(loc='best')

ax2.plot(df['tau'], df['u(tau)'], label='u(tau) - Управление',
         color='red', linewidth=2)
ax2.plot(df['tau'], df['e(tau)'], label='e(tau) - Ошибка',
         color='orange', linewidth=2)
ax2.set_xlabel('tau (время)', fontsize=12)
ax2.set_ylabel('Значение', fontsize=12)
ax2.grid(True, linestyle='--', alpha=0.6)
ax2.legend(loc='best')

plt.tight_layout()
plt.savefig('pid_results.png', dpi=150)
plt.show()

print("График сохранен в pid_results.png")