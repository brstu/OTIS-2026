#include <cstdlib>
#include <iostream>

void emitCoverageSummary() {
    std::cout << "\n--- Running gcov summary ---\n";
    const int exitCode = std::system("gcov Model_1_8.h InputSignal.h StabilityAnalyzer.h");
    if (exitCode != 0) {
        std::cout << "Coverage collection finished with code " << exitCode << ".\n";
    }
}