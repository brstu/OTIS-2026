#ifndef STABILITY_ANALYZER_H
#define STABILITY_ANALYZER_H

#include <iostream>
#include <string>

// Система устойчива, если корень характеристического уравнения |z| < 1
bool isStable(double z);

// Модель 1.1 и 2.5: z - a = 0  ->  z = a
double pole11(double a);
double pole25(double a);
// Модель 3.9: z - 1 = 0  ->  z = 1
double pole39();

// Если система не устойчива - печатает предупреждение и возвращает true
bool warnIfUnstable(const std::string& modelName, double z, std::ostream& out);

#endif