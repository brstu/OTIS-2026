#include "Plotter.h"

#include <fstream>
#include <iostream>
#include <cstdlib>

namespace {

bool write_file(const std::string& path, const std::string& content) {
    std::ofstream f(path);
    if (!f) {
        std::cerr << "Ошибка: не удалось открыть файл " << path << "\n";
        return false;
    }
    f << content;
    return true;
}

}

bool Plotter::is_gnuplot_available() {
#ifdef _WIN32
    int rc = std::system("gnuplot --version >nul 2>&1");
#else
    int rc = std::system("gnuplot --version >/dev/null 2>&1");
#endif
    return rc == 0;
}

bool Plotter::plot_results(const std::string& csv_file,
                           const std::string& png_file,
                           const std::string& title) {
    std::string s;
    s += "set terminal pngcairo size 1000,800 enhanced font 'Verdana,10'\n";
    s += "set output '" + png_file + "'\n";
    s += "set encoding utf8\n";
    s += "set datafile separator ';'\n";
    s += "set grid\n";
    s += "set multiplot layout 2,1 title '" + title + "'\n";

    s += "set xlabel 't'\n";
    s += "set ylabel 'y(t), w'\n";
    s += "plot '" + csv_file + "' every ::1 using 1:5 with linespoints lw 2 pt 7 lc rgb '#1f77b4' title 'y(t)', \\\n";
    s += "     '' every ::1 using 1:2 with lines lw 2 lc rgb '#d62728' title 'w'\n";

    s += "set ylabel 'u(t)'\n";
    s += "plot '" + csv_file + "' every ::1 using 1:4 with linespoints lw 2 pt 5 lc rgb '#2ca02c' title 'u(t)'\n";

    s += "unset multiplot\n";

    const std::string plt_file = png_file + ".plt";
    if (!write_file(plt_file, s)) return false;

    std::string cmd = "gnuplot \"" + plt_file + "\"";
    if (int rc = std::system(cmd.c_str()); rc != 0) {
        std::cerr << "Не удалось выполнить gnuplot. Скрипт сохранён: "
                  << plt_file << " — его можно открыть вручную.\n";
        return false;
    }
    return true;
}