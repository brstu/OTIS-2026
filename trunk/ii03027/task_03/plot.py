import pandas as pd
import matplotlib.pyplot as plt

def plot_results():
    try:
        df = pd.read_csv('build/simulation_results.csv')
    except FileNotFoundError:
        print("Файл simulation_results.csv не найден. Сначала запустите C++ программу.")
        return

    plt.figure(figsize=(10, 6))
    
    plt.plot(df['Time'], df['Setpoint'], 'k--', label='Уставка w(t)')
    plt.plot(df['Time'], df['Output'], 'b-', label='Выходная переменная y(t)')
    
    ax2 = plt.twinx()
    ax2.plot(df['Time'], df['Control'], 'r-', label='Управление u(t)')
    
    plt.title('Переходный процесс САУ с ПИД-регулятором')
    plt.xlabel('Время, с')
    plt.ylabel('Температура / Значение')
    ax2.set_ylabel('Управляющее воздействие')
    
    plt.grid(True)
    plt.legend(loc='upper right')
    ax2.legend(loc='center right')
    
    plt.savefig('doc/graph.png', dpi=300)
    plt.show()

if __name__ == '__main__':
    plot_results()