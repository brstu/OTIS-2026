#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <clocale>
#include "Model.h"
#include "../../task_01/src/Input.h"
#include "StabilityAnalyzer.h"

using namespace std;

template <typename InputFunc>
void testModel(Model& model, InputFunc input, int n, double h, const string& fileName) {
    ofstream file(fileName);
    double y = 0.0;

    file << "t,u,y\n";

    for (int i = 0; i < n; ++i) {
        double t = i * h;
        double u = input(t);

        file << t << ",";
        file << u << ",";
        file << y << "\n";

        y = model.calculate(y, u);
    }

    file.close();
}

int main() {
    setlocale(LC_ALL, "RU");
    int n = 0;
    cout << "Enter n: ";
    cin >> n;

    if (n <= 0) {
        cout << "n должна быть больше 0\n";
        return 1;
    }

    double a = 0.0;
    double b = 0.0;
    double h = 0.0;
    cout << "Enter a:";
    cin >> a;
    cout << "Enter b:";
    cin >> b;
    cout << "Enter h:";
    cin >> h;

    Model11 model11(a, b);
    Model25 model25(a, b);
    Model39 model39(b, h);

    warnIfUnstable("1.1", pole11(a), cout);
    warnIfUnstable("2.5", pole25(a), cout);
    warnIfUnstable("3.9", pole39(), cout);

    testModel(model11, step, n, h, "model11_step.csv");
    testModel(model11, impulse, n, h, "model11_impulse.csv");
    testModel(model11, harmonic, n, h, "model11_harmonic.csv");

    testModel(model25, step, n, h, "model25_step.csv");
    testModel(model25, impulse, n, h, "model25_impulse.csv");
    testModel(model25, harmonic, n, h, "model25_harmonic.csv");

    testModel(model39, step, n, h, "model39_step.csv");
    testModel(model39, impulse, n, h, "model39_impulse.csv");
    testModel(model39, harmonic, n, h, "model39_harmonic.csv");

    return 0;
}
