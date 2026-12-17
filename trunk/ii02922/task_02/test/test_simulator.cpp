#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "Model1_1.h"
#include "Simulator.h"
#include "test_helpers.h"

using ::testing::_;
using ::testing::InSequence;
using ::testing::Return;

namespace {

namespace fs = std::filesystem;

class SimulatorTest : public ::testing::Test {
protected:
    Model1_1 model{0.8, 1.0};
    StepSignal signal{1.0};
};

}  // namespace

// --- Проверка параметров -----------------------------------------------------

TEST_F(SimulatorTest, RejectsNonPositiveStep) {
    Simulator simulator(model, signal, 0.1);
    EXPECT_THROW(simulator.run(0), std::invalid_argument);
    EXPECT_THROW(simulator.run(-5), std::invalid_argument);
}

TEST_F(SimulatorTest, RejectsNonPositiveDt) {
    EXPECT_THROW(Simulator(model, signal, 0.0), std::invalid_argument);
    EXPECT_THROW(Simulator(model, signal, -0.1), std::invalid_argument);
}

TEST_F(SimulatorTest, StoresIntegrationStep) {
    const Simulator simulator(model, signal, 0.25);
    EXPECT_DOUBLE_EQ(simulator.dt(), 0.25);
}

// --- Содержимое таблицы ------------------------------------------------------

TEST_F(SimulatorTest, RunReturnsStepsPlusOneSamples) {
    Simulator simulator(model, signal, 0.1);
    const std::vector<Sample> data = simulator.run(3);
    ASSERT_EQ(data.size(), 4u);
    for (std::size_t i = 0; i < data.size(); ++i) {
        EXPECT_EQ(data[i].tau, static_cast<int>(i));
    }
}

TEST_F(SimulatorTest, InputColumnContainsSignalValues) {
    Simulator simulator(model, signal, 0.1);
    const std::vector<Sample> data = simulator.run(4);
    for (const Sample& sample : data) {
        EXPECT_DOUBLE_EQ(sample.u, 1.0);
    }
}

TEST_F(SimulatorTest, OutputColumnMatchesModelStepByStep) {
    Simulator simulator(model, signal, 0.1);
    const std::vector<Sample> data = simulator.run(5);

    Model1_1 reference(0.8, 1.0);
    EXPECT_DOUBLE_EQ(data[0].y, 0.0);
    for (int tau = 1; tau <= 5; ++tau) {
        EXPECT_DOUBLE_EQ(data[tau].y, reference.step(1.0, 0.1))
            << "tau = " << tau;
    }
}

TEST_F(SimulatorTest, ResetsModelBeforeRun) {
    // «Испорченное» состояние не должно влиять на результат.
    for (int i = 0; i < 10; ++i) {
        model.step(1.0, 0.1);
    }
    Simulator simulator(model, signal, 0.1);
    const std::vector<Sample> data = simulator.run(1);
    ASSERT_EQ(data.size(), 2u);
    EXPECT_DOUBLE_EQ(data[0].y, 0.0);
    EXPECT_DOUBLE_EQ(data[1].y, 1.0);
}

// --- Google Mock: проверка взаимодействия с сигналом ------------------------

TEST_F(SimulatorTest, MockSignalIsQueriedExactlyTwicePerStep) {
    MockSignal mock;
    ON_CALL(mock, value(_)).WillByDefault(Return(1.0));
    // 2*n + 1 обращений: начальная строка и по два значения на шаг.
    EXPECT_CALL(mock, value(_)).Times(2 * 3 + 1);

    Simulator simulator(model, mock, 0.1);
    const std::vector<Sample> data = simulator.run(3);
    EXPECT_EQ(data.size(), 4u);
}

TEST_F(SimulatorTest, MockSignalReceivesTimeIndicesInOrder) {
    MockSignal mock;
    InSequence sequence;
    for (int tau = 0; tau < 3; ++tau) {
        EXPECT_CALL(mock, value(tau)).Times(2).WillRepeatedly(Return(1.0));
    }
    EXPECT_CALL(mock, value(3)).Times(1).WillRepeatedly(Return(1.0));

    Simulator simulator(model, mock, 0.1);
    EXPECT_NO_THROW(simulator.run(3));
}

// --- Печать и сохранение таблицы -------------------------------------------

TEST(SimulatorTableTest, PrintTableContainsHeaderAndValues) {
    const std::vector<Sample> data = {
        Sample{0, 1.0, 0.0},
        Sample{1, 1.0, 1.0},
    };
    std::ostringstream os;
    Simulator::printTable(os, data);
    const std::string text = os.str();

    EXPECT_NE(text.find("| tau"), std::string::npos);
    EXPECT_NE(text.find("u(tau)"), std::string::npos);
    EXPECT_NE(text.find("y(tau)"), std::string::npos);
    EXPECT_NE(text.find("1.0000"), std::string::npos);
}

TEST(SimulatorTableTest, WriteTableRoundTrip) {
    const std::vector<Sample> data = {
        Sample{0, 1.0, 0.0},
        Sample{1, 1.0, 1.0},
        Sample{2, 0.5, 1.8},
    };
    const fs::path path =
        fs::temp_directory_path() / "otis_lab2_write_table_test.txt";
    fs::remove(path);

    ASSERT_NO_THROW(Simulator::writeTable(path.string(), data));
    ASSERT_TRUE(fs::exists(path));

    std::ifstream in(path);
    ASSERT_TRUE(in.is_open());
    std::string header;
    std::getline(in, header);
    EXPECT_EQ(header, "tau\tu\ty");

    int rows = 0;
    std::string line;
    while (std::getline(in, line)) {
        ++rows;
    }
    EXPECT_EQ(rows, static_cast<int>(data.size()));
    in.close();
    fs::remove(path);
}

TEST(SimulatorTableTest, WriteTableThrowsForUnavailablePath) {
    const std::vector<Sample> data = {Sample{0, 0.0, 0.0}};
    const fs::path path = fs::temp_directory_path() /
                          "otis_lab2_missing_directory_12345" / "table.txt";
    EXPECT_THROW(Simulator::writeTable(path.string(), data),
                 SimulationError);
}
