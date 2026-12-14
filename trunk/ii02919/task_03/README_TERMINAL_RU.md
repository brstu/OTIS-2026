# ЛР3, вариант 17 — сборка и Git

Проект находится в `trunk/ii02919/task_03`.

## 1. Открой корень своего репозитория

Распакуй архив и скопируй папку `trunk/ii02919/task_03` в одноимённое место внутри своего репозитория `OTIS-2026`. Затем открой Terminal:

```bash
cd /путь/к/OTIS-2026
git status
```

## 2. Создай ветку для лабораторной

```bash
git checkout main
git pull origin main
git checkout -b task_03
```

Если ветка `task_03` уже существует локально, используй `git checkout task_03` вместо создания новой.

## 3. Установи инструменты на macOS (если их ещё нет)

```bash
xcode-select --install
brew install cmake python doxygen
python3 -m pip install matplotlib
```

Для Google Test при первой конфигурации CMake нужен интернет: библиотека загружается через FetchContent.

## 4. Собери проект

Из корня репозитория:

```bash
cd trunk/ii02919/task_03
cmake -S . -B build
cmake --build build
```

## 5. Запусти тесты

```bash
ctest --test-dir build --output-on-failure
```

## 6. Запусти программу

```bash
./build/task_03
```

Выбери модель (1, 2 или 3), затем режим (0 или 1). Программа сохраняет `result.csv` и запускает скрипт графика.

Если Matplotlib не установлен:

```bash
python3 -m pip install matplotlib
python3 plot_results.py
```

## 7. Создай Doxygen-документацию

Оставаясь в `trunk/ii02919/task_03`:

```bash
doxygen Doxyfile
```

Результат появится в `doc/html`.

## 8. Вернись в корень репозитория и проверь файлы

```bash
cd ../../..
git status
```

Добавь только лабораторную:

```bash
git add trunk/ii02919/task_03
git status
```

Проверь, что в списке нет `build/`, `.DS_Store`, CSV и посторонних файлов.

## 9. Коммит и отправка на GitHub

```bash
git commit -m "Lab 3: PID controller for variant 17"
git push -u origin task_03
```

## 10. Pull Request

Если установлен GitHub CLI и выполнен `gh auth login`:

```bash
gh pr create --repo brstu/OTIS-2026 --base main --head sofapastry:task_03 --title "[task_03] Пекун ЛР3" --body "PID controller, tests, Doxygen, plots"
```

Если `gh` не установлен, создай Pull Request на GitHub вручную: base — `main`, compare — `task_03`.

**Важно:** архив не выполняет commit/push автоматически. Команды нужно запускать в своём локальном Git-репозитории, после успешной сборки и тестов.
