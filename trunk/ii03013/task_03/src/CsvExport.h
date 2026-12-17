/**
 * @file CsvExport.h
 * @brief Вывод результатов симуляции в виде таблицы (консоль и CSV-файл).
 */
#pragma once

#include <cstddef>
#include <iosfwd>
#include <string>

#include "ControlLoop.h"

/**
 * @brief Сохраняет результат симуляции в CSV-файл.
 *
 * Столбцы: step,time,setpoint,output,control,error.
 *
 * @param filename имя файла.
 * @param result результат симуляции.
 * @return true, если файл создан и записан.
 */
bool writeCsv(const std::string& filename, const LoopResult& result);

/**
 * @brief Печатает результат симуляции строгой таблицей.
 * @param out поток вывода (например, std::cout).
 * @param result результат симуляции.
 * @param maxRows максимальное число печатаемых строк; остальные пропускаются (в CSV сохраняются все).
 */
void printTable(std::ostream& out, const LoopResult& result, std::size_t maxRows);
