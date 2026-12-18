import json
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parent
BUILD = ROOT / "build"
README = ROOT / "doc" / "readme.md"
START_MARKER = "<!-- coverage-report:start -->"
END_MARKER = "<!-- coverage-report:end -->"


def percent(covered, total):
    if not total:
        return 0.0
    return covered * 100.0 / total


def format_percent(value):
    return f"{value:.1f}%"


def read_text_file(path):
    content = path.read_bytes()
    if content.startswith((b"\xff\xfe", b"\xfe\xff")):
        return content.decode("utf-16")
    return content.decode("utf-8-sig")


def parse_test_summary(test_results, test_results_path):
    test_match = re.search(
        r"(?m)^[ \t]*(\d+)% tests passed(?:, (\d+) tests failed)? out of (\d+)[ \t]*$",
        test_results,
    )
    if not test_match:
        raise ValueError(f"Could not read the test summary from {test_results_path}")
    failed = int(test_match.group(2) or 0)
    total_tests = int(test_match.group(3))
    passed = total_tests - failed
    return passed, total_tests, failed


def count_covered_functions(source_functions):
    return sum(
        function.get("execution_count", 0) > 0
        for function in source_functions
    )


def collect_function_coverage(source_functions):
    functions = []
    for function in source_functions:
        blocks_percent = function.get("blocks_percent")
        if blocks_percent is None:
            raise ValueError(
                f"Missing block coverage for {function.get('demangled_name')}"
            )
        functions.append(
            (function["demangled_name"], float(blocks_percent))
        )
    return functions


def collect_file_coverage(item, source_path, source_functions):
    if not source_path.startswith(("src/", "test/")) or not source_path.endswith(".cpp"):
        return None

    lines = item.get("lines", [])
    covered_lines = sum(line.get("count", 0) > 0 for line in lines)
    total_lines = len(lines)
    covered_functions = count_covered_functions(source_functions)
    file_coverage = (
        source_path,
        covered_lines,
        total_lines,
        covered_functions,
        len(source_functions),
    )

    function_coverage = []
    if source_path.startswith("src/"):
        function_coverage = collect_function_coverage(source_functions)
    return file_coverage, function_coverage


def collect_coverage(coverage):
    files = []
    functions = []
    application_function_count = 0
    covered_application_functions = 0

    for item in coverage.get("files", []):
        source_path = item["file"].replace("\\", "/")
        source_functions = item.get("functions", [])
        if source_path.startswith("src/"):
            application_function_count += len(source_functions)
            covered_application_functions += count_covered_functions(source_functions)

        file_coverage = collect_file_coverage(item, source_path, source_functions)
        if file_coverage is None:
            continue

        file_entry, function_entries = file_coverage
        files.append(file_entry)
        functions.extend(function_entries)

    if not files:
        raise ValueError("No project source files found in gcovr JSON.")
    if not functions:
        raise ValueError("No application functions found in gcovr JSON.")

    return (
        files,
        functions,
        application_function_count,
        covered_application_functions,
    )


def build_report_lines(
    files,
    functions,
    passed,
    total_tests,
    failed,
    application_function_count,
    covered_application_functions,
):
    total_lines = sum(item[2] for item in files)
    covered_lines = sum(item[1] for item in files)
    total_functions = sum(item[4] for item in files)
    covered_functions = sum(item[3] for item in files)

    report_lines = [
        f"- Модульных тестов пройдено: **{passed} из {total_tests}** "
        f"(ошибок: {failed}).",
        f"- Покрытие строк: **{format_percent(percent(covered_lines, total_lines))}** "
        f"({covered_lines} из {total_lines}).",
        f"- Покрытие функций: "
        f"**{format_percent(percent(covered_functions, total_functions))}** "
        f"({covered_functions} из {total_functions}).",
        f"- Покрытие функций приложения: "
        f"**{format_percent(percent(covered_application_functions, application_function_count))}** "
        f"({covered_application_functions} из {application_function_count}).",
        "",
        "| Файл | Строки | Функции |",
        "| :--- | ---: | ---: |",
    ]

    for path, hit_lines, line_count, hit_functions, function_count in files:
        report_lines.append(
            f"| `{path}` | {format_percent(percent(hit_lines, line_count))} "
            f"({hit_lines}/{line_count}) | "
            f"{format_percent(percent(hit_functions, function_count))} "
            f"({hit_functions}/{function_count}) |"
        )

    report_lines.extend(
        [
            f"| **Итого** | "
            f"**{format_percent(percent(covered_lines, total_lines))}** "
            f"({covered_lines}/{total_lines}) | "
            f"**{format_percent(percent(covered_functions, total_functions))}** "
            f"({covered_functions}/{total_functions}) |",
            "",
            "### Покрытие функций приложения",
            "",
            "| Функция | Покрытие блоков |",
            "| :--- | ---: |",
        ]
    )
    for name, blocks_percent in functions:
        report_lines.append(f"| `{name}` | {format_percent(blocks_percent)} |")

    report_lines.extend(
        [
            "",
            "Подробный HTML-отчет: [`build/coverage.html`](../build/coverage.html).",
        ]
    )
    return report_lines


def update_readme_report(readme, report_lines):
    if readme.count(START_MARKER) != 1 or readme.count(END_MARKER) != 1:
        raise ValueError("Coverage report markers are missing or duplicated in readme.md.")
    start = readme.index(START_MARKER) + len(START_MARKER)
    end = readme.index(END_MARKER)
    if end < start:
        raise ValueError("Coverage report markers are in the wrong order.")

    return (
        readme[:start]
        + "\n"
        + "\n".join(report_lines)
        + "\n"
        + readme[end:]
    )


def print_application_coverage(
    functions,
    passed,
    total_tests,
    application_function_count,
    covered_application_functions,
):
    print()
    print("Покрытие функций приложения (gcovr)")
    print(f"{'Функция':<58} Покрытие")
    print("-" * 72)
    for name, blocks_percent in functions:
        print(f"{name:<58} {format_percent(blocks_percent):>8}")
    print("-" * 72)
    print(
        f"Итого функций приложения: "
        f"{covered_application_functions}/{application_function_count} "
        f"({format_percent(percent(covered_application_functions, application_function_count))}); "
        f"тестов пройдено: {passed}/{total_tests}."
    )


def main():
    coverage_path = BUILD / "coverage.json"
    test_results_path = BUILD / "test_results.txt"
    coverage = json.loads(coverage_path.read_text(encoding="utf-8"))
    test_results = read_text_file(test_results_path)

    passed, total_tests, failed = parse_test_summary(test_results, test_results_path)
    (
        files,
        functions,
        application_function_count,
        covered_application_functions,
    ) = collect_coverage(coverage)

    files.sort()
    functions.sort(key=lambda item: item[0])

    report_lines = build_report_lines(
        files,
        functions,
        passed,
        total_tests,
        failed,
        application_function_count,
        covered_application_functions,
    )

    readme = README.read_text(encoding="utf-8")
    updated = update_readme_report(readme, report_lines)
    README.write_text(updated, encoding="utf-8")

    print_application_coverage(
        functions,
        passed,
        total_tests,
        application_function_count,
        covered_application_functions,
    )


if __name__ == "__main__":
    main()
