/** @file Output.h
 * @brief Таблица переходного процесса и автономный векторный график.
 */
#pragma once
#include "Control.h"
#include <iosfwd>

namespace pid14 {
/// Записывает заголовок и ровно одну строку на каждое применение управления.
void writeCsv(std::ostream& out, const Result& result);
/// Изображает температуру, задание, разомкнутый контур и управление.
void writeSvg(std::ostream& out, const Result& result);
/// Возвращает сообщение о фактической причине остановки.
const char* message(Stop stop);
}
