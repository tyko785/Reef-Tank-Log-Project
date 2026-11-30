#include <gtest/gtest.h>
#include <algorithm>
#include <sstream>
#include "Loader.hpp"

namespace {
const std::string kSmall = std::string(TEST_DATA_DIR) + "/small.csv";
const std::string kRow = "2026-10-01,08:00,JBJ65,78,1.025,8.15,8.6,425,1340,9,0.06";

Reading sample() {
    ReefLog log;
    std::istringstream in(kRow);
    loadFromStream(in, log);
    return log.allReadings().front();
}
}  // namespace

// ---------- loading ----------

TEST(LoadFromStream, CountsAcceptedRows) {
    ReefLog log;
    std::istringstream in(kRow);
    EXPECT_EQ(loadFromStream(in, log).accepted, 1u);
}

TEST(LoadFromStream, SkipsHeader) {
    ReefLog log;
    std::istringstream in("date,time,tank\n" + kRow);
    EXPECT_EQ(loadFromStream(in, log).rejected, 0u);
}

TEST(LoadFromStream, CountsMalformedRowAsRejected) {
    ReefLog log;
    std::istringstream in("garbage,row\n");
    EXPECT_EQ(loadFromStream(in, log).rejected, 1u);
}

TEST(LoadFromStream, CountsDuplicateAsRejected) {
    ReefLog log;
    std::istringstream in(kRow + "\n" + kRow);
    EXPECT_EQ(loadFromStream(in, log).rejected, 1u);
}

TEST(LoadFromStream, EmptyInputLoadsNothing) {
    ReefLog log;
    std::istringstream in("");
    EXPECT_EQ(loadFromStream(in, log).accepted, 0u);
}

TEST(LoadFromFile, MissingFileIsNullopt) {
    ReefLog log;
    EXPECT_FALSE(loadFromFile("no_such_file.csv", log).has_value());
}

TEST(LoadFromFile, FixtureAcceptsGoodRows) {
    ReefLog log;
    EXPECT_EQ(loadFromFile(kSmall, log)->accepted, 4u);
}

TEST(LoadFromFile, FixtureRejectsBadRow) {
    ReefLog log;
    EXPECT_EQ(loadFromFile(kSmall, log)->rejected, 1u);
}

TEST(LoadFromFile, FixtureChainsRetest) {
    ReefLog log;
    loadFromFile(kSmall, log);
    EXPECT_EQ(log.findDay("2026-10-02")->size(), 2u);
}

TEST(LoadFromFile, ProjectDataLoadsAllRows) {
    ReefLog log;
    EXPECT_EQ(loadFromFile(std::string(TEST_DATA_DIR) + "/water_tests_snapshot.csv", log)->accepted, 38u);
}

// ---------- saving ----------

TEST(ToCsvRow, RoundTripsThroughParser) {
    EXPECT_EQ(toCsvRow(sample()), kRow);
}

TEST(SaveToStream, StartsWithHeader) {
    ReefLog log;
    std::ostringstream out;
    saveToStream(out, log);
    EXPECT_EQ(out.str().rfind("date,time,tank", 0), 0u);
}

TEST(SaveToStream, SavedLogReloadsSameCount) {
    ReefLog original, reloaded;
    loadFromFile(kSmall, original);
    std::stringstream buffer;
    saveToStream(buffer, original);
    EXPECT_EQ(loadFromStream(buffer, reloaded).accepted, original.readingCount());
}

TEST(SaveToFile, WritesToWritablePath) {
    ReefLog log;
    EXPECT_TRUE(saveToFile(::testing::TempDir() + "reef_save_test.csv", log));
}

TEST(SaveToFile, FailsOnMissingDirectory) {
    ReefLog log;
    EXPECT_FALSE(saveToFile("no_such_dir/sub/out.csv", log));
}

TEST(AppendToFile, AddsOneLine) {
    const std::string path = ::testing::TempDir() + "reef_append_test.csv";
    { ReefLog empty; saveToFile(path, empty); }
    appendToFile(path, sample());
    ReefLog log;
    EXPECT_EQ(loadFromFile(path, log)->accepted, 1u);
}

TEST(AppendToFile, KeepsExistingLines) {
    const std::string path = ::testing::TempDir() + "reef_append_keep.csv";
    ReefLog original;
    loadFromFile(kSmall, original);
    saveToFile(path, original);
    Reading extra = sample();
    extra.date = "2026-10-04";
    appendToFile(path, extra);
    ReefLog log;
    EXPECT_EQ(loadFromFile(path, log)->accepted, original.readingCount() + 1);
}

TEST(AppendToFile, FailsOnMissingDirectory) {
    EXPECT_FALSE(appendToFile("no_such_dir/sub/out.csv", sample()));
}