#include "Simulation.h"
#include <gtest/gtest.h>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

namespace otis14 {
TEST(Simulation, InvalidSignal) {
    EXPECT_THROW(selectSignal(4), std::invalid_argument);
}
TEST(Simulation, StepCountBounds) {
    Model1_3 m(0, 0, 1);
    EXPECT_THROW(simulate(m, 0, selectSignal(1)), std::invalid_argument);
    EXPECT_THROW(simulate(m, 100001, selectSignal(1)), std::invalid_argument);
    EXPECT_EQ(simulate(m, 100000, selectSignal(1)).size(), 100000u);
}
TEST(Simulation, OverflowStopsCalculation) {
    Model1_3 m(2, 0, 0, std::numeric_limits<double>::max());
    EXPECT_THROW(simulate(m, 2, selectSignal(2)), std::overflow_error);
}
TEST(Simulation, RepeatStartsFromInitialConditions) {
    Model1_3 m(0.5, 0.25, 1, 4);
    simulate(m, 6, selectSignal(3));
    EXPECT_DOUBLE_EQ(simulate(m, 1, selectSignal(1)).front().output, 4);
}
TEST(Simulation, CsvUsesUpdatedOutput) {
    Model1_3 m(0.5, 0, 1);
    std::ostringstream out;
    writeCsv(out, simulate(m, 2, selectSignal(2)));
    EXPECT_EQ(out.str(), "k,u(k),y(k+1)\n0,1,1\n1,0,0.5\n");
}
TEST(Chart, OneSample) {
    Model3_1 m(0.15, 0.5);
    std::ostringstream out;
    writeChart(out, simulate(m, 1, selectSignal(1)), m.getTitle(), 1);
    EXPECT_NE(out.str().find("Model 3.1  /  Step"), std::string::npos);
    EXPECT_NE(out.str().find("cy='98'"), std::string::npos);
    EXPECT_EQ(out.str().find("nan"), std::string::npos);
}
TEST(Chart, LongSeries) {
    Model2_7 m(0.75, 0.5, 0.2);
    std::ostringstream out;
    writeChart(out, simulate(m, 100, selectSignal(3)), m.getTitle(), 3);
    EXPECT_NE(out.str().find("Harmonic"), std::string::npos);
    EXPECT_NE(out.str().find(">99</text>"), std::string::npos);
    EXPECT_EQ(out.str().find("<circle"), std::string::npos);
}
}
