#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Model1_1.h"
#include "OutputPathSanitizer.h"
#include "SimulationError.h"
#include "SimulationTable.h"
#include "Simulator.h"
#include "TableFileWriter.h"
#include "TablePrinter.h"
#include "test_helpers.h"

using ::testing::_;
using ::testing::InSequence;
using ::testing::Return;

namespace {

namespace fs = std::filesystem;

SimulationTable makeSampleTable() {
    return SimulationTable({
        Sample{0, 1.0, 0.0},
        Sample{1, 1.0, 2.5},
        Sample{2, 0.5, -1.5},
        Sample{3, 0.0, 4.0},
    });
}

}  // namespace

// ======================= SimulationTable ===================================

TEST(SimulationTableTest, NewTableIsEmpty) {
    const SimulationTable table;
    EXPECT_TRUE(table.empty());
    EXPECT_EQ(table.size(), 0u);
    EXPECT_TRUE(table.samples().empty());
}

TEST(SimulationTableTest, AddAndIndexAccess) {
    SimulationTable table;
    table.add(Sample{0, 1.0, 0.0});
    table.add(Sample{1, 1.0, 0.8});
    EXPECT_FALSE(table.empty());
    ASSERT_EQ(table.size(), 2u);
    EXPECT_EQ(table.at(0).tau, 0);
    EXPECT_EQ(table[1].tau, 1);
    EXPECT_DOUBLE_EQ(table[1].y, 0.8);
    EXPECT_EQ(table.samples().size(), 2u);
}

TEST(SimulationTableTest, AtThrowsForOutOfRangeIndex) {
    const SimulationTable table = makeSampleTable();
    EXPECT_THROW((void)table.at(4), std::out_of_range);
}

TEST(SimulationTableTest, ComputesSummaryValues) {
    const SimulationTable table = makeSampleTable();
    EXPECT_DOUBLE_EQ(table.minOutput(), -1.5);
    EXPECT_DOUBLE_EQ(table.maxOutput(), 4.0);
    EXPECT_DOUBLE_EQ(table.finalOutput(), 4.0);
}

TEST(SimulationTableTest, SummaryMethodsRejectEmptyTable) {
    const SimulationTable empty;
    EXPECT_THROW((void)empty.minOutput(), SimulationError);
    EXPECT_THROW((void)empty.maxOutput(), SimulationError);
    EXPECT_THROW((void)empty.finalOutput(), SimulationError);
}

TEST(SimulationTableTest, ConstructorStoresVector) {
    const std::vector<Sample> rows = {Sample{0, 0.0, 0.0}};
    const SimulationTable table(rows);
    ASSERT_EQ(table.size(), 1u);
    EXPECT_EQ(table[0].tau, 0);
}

// ======================= Simulator =========================================

TEST(SimulatorTest, RejectsNonPositiveSteps) {
    Model1_1 model;
    StepSignal signal;
    Simulator simulator(model, signal, 0.1);
    EXPECT_THROW((void)simulator.run(0), std::invalid_argument);
    EXPECT_THROW((void)simulator.run(-5), std::invalid_argument);
}

TEST(SimulatorTest, RejectsNonPositiveDt) {
    Model1_1 model;
    StepSignal signal;
    EXPECT_THROW(Simulator(model, signal, 0.0), std::invalid_argument);
    EXPECT_THROW(Simulator(model, signal, -0.1), std::invalid_argument);
}

TEST(SimulatorTest, StoresIntegrationStep) {
    Model1_1 model;
    StepSignal signal;
    const Simulator simulator(model, signal, 0.25);
    EXPECT_DOUBLE_EQ(simulator.dt(), 0.25);
}

TEST(SimulatorTest, RunReturnsStepsPlusOneRows) {
    Model1_1 model;
    StepSignal signal;
    Simulator simulator(model, signal, 0.1);
    const SimulationTable table = simulator.run(3);
    ASSERT_EQ(table.size(), 4u);
    for (std::size_t i = 0; i < table.size(); ++i) {
        EXPECT_EQ(table[i].tau, static_cast<int>(i));
    }
}

TEST(SimulatorTest, InputColumnContainsSignalValues) {
    Model1_1 model;
    StepSignal signal(2.0);
    Simulator simulator(model, signal, 0.1);
    const SimulationTable table = simulator.run(4);
    for (const Sample& sample : table.samples()) {
        EXPECT_DOUBLE_EQ(sample.u, 2.0);
    }
}

TEST(SimulatorTest, OutputColumnMatchesModelSteps) {
    Model1_1 model(0.8, 1.0);
    StepSignal signal;
    Simulator simulator(model, signal, 0.1);
    const SimulationTable table = simulator.run(5);

    Model1_1 reference(0.8, 1.0);
    EXPECT_DOUBLE_EQ(table[0].y, 0.0);
    for (int tau = 1; tau <= 5; ++tau) {
        EXPECT_DOUBLE_EQ(table[tau].y, reference.step(1.0, 0.1))
            << "tau = " << tau;
    }
}

TEST(SimulatorTest, ResetsModelBeforeRun) {
    Model1_1 model(0.8, 1.0);
    for (int i = 0; i < 10; ++i) {
        model.step(1.0, 0.1);
    }
    StepSignal signal;
    Simulator simulator(model, signal, 0.1);
    const SimulationTable table = simulator.run(1);
    ASSERT_EQ(table.size(), 2u);
    EXPECT_DOUBLE_EQ(table[0].y, 0.0);
    EXPECT_DOUBLE_EQ(table[1].y, 1.0);
}

TEST(SimulatorMockTest, MockSignalIsQueriedTwicePerStep) {
    Model1_1 model;
    MockSignal signal;
    ON_CALL(signal, value(_)).WillByDefault(Return(1.0));
    EXPECT_CALL(signal, value(_)).Times(2 * 3 + 1);

    Simulator simulator(model, signal, 0.1);
    const SimulationTable table = simulator.run(3);
    EXPECT_EQ(table.size(), 4u);
}

TEST(SimulatorMockTest, MockSignalIndicesGoInTimeOrder) {
    Model1_1 model;
    MockSignal signal;
    InSequence sequence;
    for (int tau = 0; tau < 3; ++tau) {
        EXPECT_CALL(signal, value(tau)).Times(2).WillRepeatedly(Return(1.0));
    }
    EXPECT_CALL(signal, value(3)).Times(1).WillRepeatedly(Return(1.0));

    Simulator simulator(model, signal, 0.1);
    EXPECT_NO_THROW((void)simulator.run(3));
}

TEST(SimulatorMockTest, CallsResetOnceAndStepForEachStep) {
    MockModel model;
    MockSignal signal;
    EXPECT_CALL(signal, value(_)).WillRepeatedly(Return(1.0));

    InSequence sequence;
    EXPECT_CALL(model, reset()).Times(1);
    EXPECT_CALL(model, step(1.0, 0.25)).Times(3).WillRepeatedly(Return(0.5));

    Simulator simulator(model, signal, 0.25);
    const SimulationTable table = simulator.run(3);
    ASSERT_EQ(table.size(), 4u);
    EXPECT_DOUBLE_EQ(table[3].y, 0.5);
}

// ======================= TablePrinter ======================================

TEST(TablePrinterTest, PrintsHeaderAndFormattedRows) {
    const SimulationTable table = {
        Sample{0, 1.0, 0.0},
        Sample{1, 1.0, 0.5},
    };
    std::ostringstream out;
    TablePrinter::print(out, table);
    const std::string text = out.str();

    EXPECT_NE(text.find("| tau  |"), std::string::npos);
    EXPECT_NE(text.find("u(tau)"), std::string::npos);
    EXPECT_NE(text.find("y(tau)"), std::string::npos);
    EXPECT_NE(text.find("1.0000"), std::string::npos);
    EXPECT_NE(text.find("0.5000"), std::string::npos);
}

TEST(TablePrinterTest, FormatsZeroRowAndEmptyTable) {
    const SimulationTable empty;
    std::ostringstream emptyOut;
    TablePrinter::print(emptyOut, empty);
    EXPECT_NE(emptyOut.str().find("+------+"), std::string::npos);
    EXPECT_EQ(emptyOut.str().find("|    0 |"), std::string::npos);

    const SimulationTable single = {Sample{0, 0.0, 0.0}};
    std::ostringstream singleOut;
    TablePrinter::print(singleOut, single);
    EXPECT_NE(singleOut.str().find("|    0 |"), std::string::npos);
}

// ======================= OutputPathSanitizer ===============================

TEST(OutputPathSanitizerTest, PreservesAllowedPathCharacters) {
    const std::string path = "C:\\results\\dir_1/file-2.txt";
    EXPECT_EQ(OutputPathSanitizer::sanitize(path), path);
}

TEST(OutputPathSanitizerTest, StripsDisallowedCharacters) {
    EXPECT_EQ(OutputPathSanitizer::sanitize("my file?.txt"), "myfile.txt");
    EXPECT_EQ(OutputPathSanitizer::sanitize("a<b>c|d.txt"), "abcd.txt");
}

TEST(OutputPathSanitizerTest, RejectsDangerousOrEmptyPaths) {
    EXPECT_THROW(OutputPathSanitizer::sanitize(""), SimulationError);
    EXPECT_THROW(OutputPathSanitizer::sanitize("???"), SimulationError);
    EXPECT_THROW(OutputPathSanitizer::sanitize("."), SimulationError);
    EXPECT_THROW(OutputPathSanitizer::sanitize(".."), SimulationError);
    EXPECT_THROW(OutputPathSanitizer::sanitize("../secret.txt"),
                 SimulationError);
    EXPECT_THROW(OutputPathSanitizer::sanitize("dir/../file.txt"),
                 SimulationError);
}

// ======================= TableFileWriter ===================================

TEST(TableFileWriterTest, WritesHeaderAndDataRows) {
    const SimulationTable table = makeSampleTable();
    const fs::path path =
        fs::temp_directory_path() / "otis_lab1_table_roundtrip.txt";
    fs::remove(path);

    ASSERT_NO_THROW(TableFileWriter::write(path.string(), table));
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
    EXPECT_EQ(rows, static_cast<int>(table.size()));
    in.close();
    fs::remove(path);
}

TEST(TableFileWriterTest, ThrowsWhenDirectoryDoesNotExist) {
    const SimulationTable table = {Sample{0, 0.0, 0.0}};
    const fs::path path =
        fs::temp_directory_path() / "otis_lab1_missing_dir_98765" / "out.txt";
    EXPECT_THROW(TableFileWriter::write(path.string(), table), SimulationError);
}

TEST(TableFileWriterTest, RejectsPathTraversalBeforeOpeningFile) {
    const SimulationTable table = {Sample{0, 0.0, 0.0}};
    const fs::path path =
        fs::temp_directory_path() / ".." / "otis_lab1_forbidden.txt";
    EXPECT_THROW(TableFileWriter::write(path.string(), table), SimulationError);
}

TEST(TableFileWriterTest, RejectsEmptyOrInvalidPath) {
    const SimulationTable table = {Sample{0, 0.0, 0.0}};
    EXPECT_THROW(TableFileWriter::write("", table), SimulationError);
    EXPECT_THROW(TableFileWriter::write("???", table), SimulationError);
}
