import pandas as pd
import matplotlib.pyplot as plt
import os 

def plot_results():
    try:
        df = pd.read_csv('build/simulation_results.csv')
        print("Файл данных найден в папке build.")
    except FileNotFoundError:
        try:
            df = pd.read_csv('simulation_results.csv')
            print("Файл данных найден в текущей папке.")
        except FileNotFoundError:
            print("ОШИБКА: Файл simulation_results.csv не найден!")
            print("Сначала запустите C++ программу (например, через run_all.bat).")
            return

    save_dir = 'doc/screen'
    if not os.path.exists(save_dir):
        os.makedirs(save_dir)
        print(f"Создана папка для сохранения: {save_dir}")

    _, ax1 = plt.subplots(figsize=(10, 6))
    
    line1 = ax1.plot(df['Time'], df['Setpoint'], 'k--', label='Уставка w(t)')
    line2 = ax1.plot(df['Time'], df['Output'], 'b-', label='Выходная переменная y(t)')
    
    ax1.set_xlabel('Время, с')
    ax1.set_ylabel('Значение выхода / Уставка')
    ax1.grid(True)

    ax2 = ax1.twinx()
    line3 = ax2.plot(df['Time'], df['Control'], 'r-', label='Управление u(t)')
    ax2.set_ylabel('Управляющее воздействие')

    lines = line1 + line2 + line3
    labels = [line.get_label() for line in lines]
    ax1.legend(lines, labels, loc='best')

    plt.title('Переходный процесс САУ с ПИД-регулятором')
    plt.tight_layout()
    
    save_path = os.path.join(save_dir, 'graph.png')
    try:
        plt.savefig(save_path, dpi=300)
        print(f"УСПЕХ: График сохранен по пути: {save_path}")
    except Exception as e:
        print(f"ОШИБКА при сохранении графика: {e}")
    
    print("Открываем окно с графиком...")
    plt.show()

if __name__ == '__main__':
    plot_results()