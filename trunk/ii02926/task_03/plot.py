"""
@file plot.py
@brief Графики переходного процесса по файлу pid_result.csv (ЛР №3, ii02926).

Файл создаёт программа ii02926_task_03. Формат: разделитель ';', заголовок
``t;w;e;u;y``. Сверху рисуется выход объекта y(t) и уставка w, снизу -
управляющее воздействие u(t).

Примеры запуска::

    python plot.py
    python plot.py pid_result.csv doc/images/pid_w10.png --title "w = 10" --no-show
"""
import argparse
import csv
import sys
from pathlib import Path

import matplotlib

COLUMNS = ("t", "w", "e", "u", "y")


def parse_args(argv):
    """Разбирает аргументы командной строки."""
    parser = argparse.ArgumentParser(description="График переходного процесса ПИД-регулятора")
    parser.add_argument("csv_path", nargs="?", default="pid_result.csv",
                        help="входной CSV (по умолчанию pid_result.csv)")
    parser.add_argument("png_path", nargs="?", default="graph.png",
                        help="выходной PNG (по умолчанию graph.png)")
    parser.add_argument("--title", default="", help="дополнение к заголовку (например, параметры ПИД)")
    parser.add_argument("--no-show", action="store_true",
                        help="только сохранить файл, окно не открывать")
    return parser.parse_args(argv)


def to_float(text):
    """Переводит строку в число; десятичная запятая допустима."""
    return float(text.strip().replace(",", "."))


def load_csv(path):
    """
    Читает результаты симуляции.

    @param path Путь к CSV.
    @return Словарь «имя колонки -> список чисел».
    @raises ValueError если заголовок не t;w;e;u;y или файл не содержит строк данных.
    """
    data = {name: [] for name in COLUMNS}
    with open(path, encoding="utf-8", newline="") as file:
        reader = csv.reader(file, delimiter=";")
        header = next(reader, None)
        if header is None or tuple(h.strip() for h in header) != COLUMNS:
            raise ValueError("ожидался заголовок t;w;e;u;y, получено: %r" % (header,))
        for row in reader:
            if len(row) != len(COLUMNS):
                continue  # пустая или неполная строка
            for name, cell in zip(COLUMNS, row):
                data[name].append(to_float(cell))
    if not data["t"]:
        raise ValueError("в файле нет строк данных")
    return data


def overshoot_percent(w, y):
    """
    Перерегулирование в процентах: (y_max - w) / w * 100 при w > 0.

    Для w <= 0 или если выход ни разу не превысил уставку возвращает None.
    """
    target = w[-1]
    if target <= 0:
        return None
    excess = max(y) - target
    return excess / target * 100.0 if excess > 0 else None


def build_figure(data, extra_title):
    """Строит рисунок из двух панелей и возвращает его."""
    import matplotlib.pyplot as plt

    t, w, u, y = data["t"], data["w"], data["u"], data["y"]
    fig, (ax_y, ax_u) = plt.subplots(2, 1, figsize=(8, 7), sharex=True)

    ax_y.plot(t, y, "b-o", markersize=3, label="y(t) - выход объекта")
    ax_y.plot(t, w, "k--", label="w - уставка")
    ax_y.set_ylabel("выход")
    ax_y.grid(True)
    ax_y.legend(loc="best")

    title = "Переходный процесс (ПИД-регулятор)"
    sigma = overshoot_percent(w, y)
    notes = ["y(конец) = %.4f" % y[-1]]
    if sigma is not None:
        notes.append("перерегулирование %.2f %%" % sigma)
    title += "\n" + ", ".join(notes)
    if extra_title:
        title += "\n" + extra_title
    ax_y.set_title(title)

    ax_u.plot(t, u, "r-", label="u(t) - управление ПИД")
    ax_u.set_xlabel("t (номер такта)")
    ax_u.set_ylabel("управление")
    ax_u.grid(True)
    ax_u.legend(loc="best")

    fig.tight_layout()
    return fig


def main(argv=None):
    """Точка входа. Возвращает код завершения процесса."""
    args = parse_args(sys.argv[1:] if argv is None else argv)

    if args.no_show:
        matplotlib.use("Agg")  # без окна: для батников и автоматизации

    try:
        data = load_csv(args.csv_path)
    except (OSError, ValueError) as error:
        print("Ошибка чтения %s: %s" % (args.csv_path, error), file=sys.stderr)
        return 1

    fig = build_figure(data, args.title)
    out_path = Path(args.png_path)
    if out_path.parent != Path("."):
        out_path.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out_path, dpi=150)
    print("График сохранён: %s" % out_path)

    if not args.no_show:
        import matplotlib.pyplot as plt
        plt.show()
    return 0


if __name__ == "__main__":
    sys.exit(main())
