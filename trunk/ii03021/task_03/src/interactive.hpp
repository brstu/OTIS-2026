/**
 * @file interactive.hpp
 * @brief Диалоговый ввод параметров в консоли (с проверкой и значениями по умолчанию).
 */
#pragma once

#include <iosfwd>

#include "cli.hpp"

namespace pidlab {

/**
 * @brief Запросить у пользователя все параметры симуляции.
 *
 * Запрашиваются: модель, её коэффициенты, режим (А/Б), n или epsilon, уставка w,
 * начальная температура y0, коэффициенты ПИД, шаг dt, пределы актуатора, шаг печати
 * таблицы и необходимость графика. Пустой ввод означает «значение по умолчанию»
 * (оно показано в квадратных скобках). Некорректный ввод запрашивается повторно.
 *
 * @param in  входной поток
 * @param out выходной поток
 * @param[in,out] opts параметры запуска (результат записывается сюда)
 * @return false, если ввод закончился (EOF) до завершения диалога
 */
bool runInteractiveSetup(std::istream& in, std::ostream& out, CliOptions& opts);

/**
 * @brief Задать вопрос «да/нет».
 * @param in  входной поток
 * @param out выходной поток
 * @param question текст вопроса
 * @param defaultYes значение по умолчанию при пустом вводе
 * @return ответ пользователя (при EOF — false)
 */
bool askYesNo(std::istream& in, std::ostream& out, const std::string& question, bool defaultYes);

}  // namespace pidlab
