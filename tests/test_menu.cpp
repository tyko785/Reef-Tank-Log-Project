#include <gtest/gtest.h>
#include <sstream>
#include "Menu.hpp"

namespace {
// CSV row (used by Update) and the same test typed into guided entry, one value per line.
const std::string kRow = "2026-10-01,08:00,JBJ65,78,1.025,8.15,8.6,425,1340,9,0.06";
const std::string kGood = "2026-10-01\n08:00\nJBJ65\n78\n1.025\n8.15\n8.6\n425\n1340\n9\n0.06\n";
const std::string kLowAlk = "2026-10-02\n08:00\nJBJ65\n78\n1.025\n8.15\n6.0\n425\n1340\n9\n0.06\n";
const std::string kHealthyValues = "78\n1.025\n8.15\n8.6\n425\n1340\n9\n0.06\n";

// Runs the menu on scripted input and returns everything it printed.
std::string run(ReefLog& log, const std::string& input, const std::string& today = "") {
    std::istringstream in(input);
    std::ostringstream out;
    Session s{log, in, out, "unused.csv", 65, today};
    runMenu(s);
    return out.str();
}

// Runs the startup prompt on scripted input.
std::string offer(ReefLog& log, const std::string& input, const std::string& today) {
    std::istringstream in(input);
    std::ostringstream out;
    Session s{log, in, out, "unused.csv", 65, today};
    offerTodaysTest(s);
    return out.str();
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}
}  // namespace

TEST(Menu, QuitExitsCleanly) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "0\n"), "Reef Tank Log"));
}

TEST(Menu, UnknownOptionIsReported) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "x\n0\n"), "Unknown option."));
}

TEST(Menu, ShowAllOnEmptyLog) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "1\n0\n"), "No tests to display."));
}

TEST(Menu, AddStoresReading) {
    ReefLog log;
    run(log, "4\n" + kGood + "0\n");
    EXPECT_EQ(log.readingCount(), 1u);
}

TEST(Menu, AddLowAlkDosesReefCodeB) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "4\n" + kLowAlk + "n\n0\n"), "Brightwell Reef Code B"));
}

TEST(Menu, LowAlkAndCalciumWarnsToSpaceParts) {
    ReefLog log;
    const std::string test = "2026-10-02\n08:00\nJBJ65\n78\n1.025\n8.15\n6.0\n400\n1340\n9\n0.06\nn\n";
    EXPECT_TRUE(contains(run(log, "4\n" + test + "0\n"), "60 seconds apart"));
}

TEST(Menu, AddInvalidDateIsRejected) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "4\nyesterday\n08:00\nJBJ65\n0\n"), "Invalid date or time."));
}

TEST(Menu, AddRepromptsNonNumber) {
    ReefLog log;
    const std::string test = "2026-10-01\n08:00\nJBJ65\nwarm\n" + kHealthyValues;
    EXPECT_TRUE(contains(run(log, "4\n" + test + "0\n"), "Enter a number."));
}

TEST(Menu, AddStoresAfterReprompt) {
    ReefLog log;
    run(log, "4\n2026-10-01\n08:00\nJBJ65\nwarm\n" + kHealthyValues + "0\n");
    EXPECT_EQ(log.readingCount(), 1u);
}

TEST(Menu, AddRejectsImpossibleSalinity) {
    ReefLog log;
    const std::string test = "2026-10-01\n08:00\nJBJ65\n78\n3.0\n8.15\n8.6\n425\n1340\n9\n0.06\n";
    EXPECT_TRUE(contains(run(log, "4\n" + test + "0\n"), "physically impossible"));
}

TEST(Menu, AddEnterAcceptsTodayAndDefaults) {
    ReefLog log;
    run(log, "4\n\n\n\n" + kHealthyValues + "0\n", "2026-10-05");
    EXPECT_EQ(log.findDay("2026-10-05")->latest()->time, "08:00");
}

TEST(Menu, LowReadingOffersRetest) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "4\n" + kLowAlk + "n\n0\n"), "Log a retest now?"));
}

TEST(Menu, RetestYesChainsSecondReading) {
    ReefLog log;
    run(log, "4\n" + kLowAlk + "y\n\n14:00\n\n" + kHealthyValues + "0\n");
    EXPECT_EQ(log.findDay("2026-10-02")->size(), 2u);
}

TEST(Menu, RetestNoStoresOnlyFirstReading) {
    ReefLog log;
    run(log, "4\n" + kLowAlk + "n\n0\n");
    EXPECT_EQ(log.readingCount(), 1u);
}

TEST(Menu, HealthyReadingDoesNotOfferRetest) {
    ReefLog log;
    EXPECT_FALSE(contains(run(log, "4\n" + kGood + "0\n"), "Log a retest now?"));
}

TEST(Menu, FindMissingDayReportsNotFound) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "2\n2026-10-01\n0\n"), "No test found"));
}

TEST(Menu, FindRejectsBadDate) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "2\nyesterday\n0\n"), "Invalid date."));
}

TEST(Menu, DeleteRemovesDay) {
    ReefLog log;
    run(log, "4\n" + kGood + "6\n2026-10-01\n0\n");
    EXPECT_EQ(log.dayCount(), 0u);
}

TEST(Menu, StatsOnEmptyRangeSaysNoData) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "7\n2026-10-01\n2026-10-05\n0\n"), "No data in that range."));
}

TEST(Menu, AlertsOnHealthyLogSaysAllInRange) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "4\n" + kGood + "8\n0\n"), "All readings in range."));
}

TEST(Menu, ShowAllListsAddedDay) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "4\n" + kGood + "1\n0\n"), "1 days, 1 readings."));
}

TEST(Menu, FindExistingDayShowsRow) {
    ReefLog log;
    std::string out = run(log, "4\n" + kGood + "2\n2026-10-01\n0\n");
    EXPECT_TRUE(contains(out, "2026-10-01  08:00"));
}

TEST(Menu, RangeShowsDayInside) {
    ReefLog log;
    std::string out = run(log, "4\n" + kGood + "3\n2026-09-30\n2026-10-02\n0\n");
    EXPECT_TRUE(contains(out, "2026-10-01  08:00"));
}

TEST(Menu, UpdateReplacesReading) {
    ReefLog log;
    run(log, "4\n" + kGood + "5\n" + "2026-10-01,08:00,JBJ65,78,1.025,8.15,9.9,425,1340,9,0.06\n0\n");
    EXPECT_DOUBLE_EQ(log.findDay("2026-10-01")->latest()->alk, 9.9);
}

TEST(Menu, UpdateMissingReadingSuggestsAdd) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "5\n" + kRow + "\n0\n"), "Use Add instead."));
}

TEST(Menu, StatsShowsAverage) {
    ReefLog log;
    std::string out = run(log, "4\n" + kGood + "7\n2026-10-01\n2026-10-01\n0\n");
    EXPECT_TRUE(contains(out, "avg"));
}

TEST(Menu, AlertsReportsLowAlk) {
    ReefLog log;
    EXPECT_TRUE(contains(run(log, "4\n" + kLowAlk + "n\n8\n0\n"), "LOW"));
}

TEST(Menu, SaveReportsPath) {
    ReefLog log;
    std::string path = ::testing::TempDir() + "reef_menu_save.csv";
    EXPECT_TRUE(contains(run(log, "9\n" + path + "\n0\n"), "Saved to"));
}

// ---------- autosave ----------

TEST(Autosave, AddAppendsToCsvWhenEnabled) {
    ReefLog log;
    std::istringstream in("4\n" + kGood + "0\n");
    std::ostringstream out;
    Session s{log, in, out, ::testing::TempDir() + "reef_autosave.csv", 65, "", "JBJ65", true};
    runMenu(s);
    EXPECT_TRUE(contains(out.str(), "Appended to"));
}

TEST(Autosave, OffByDefault) {
    ReefLog log;
    EXPECT_FALSE(contains(run(log, "4\n" + kGood + "0\n"), "Appended to"));
}

TEST(Autosave, DeleteRewritesCsvWhenEnabled) {
    ReefLog log;
    std::istringstream in("4\n" + kGood + "6\n2026-10-01\n0\n");
    std::ostringstream out;
    Session s{log, in, out, ::testing::TempDir() + "reef_autosave_delete.csv", 65, "", "JBJ65", true};
    runMenu(s);
    EXPECT_TRUE(contains(out.str(), "Saved to"));
}

// ---------- startup prompt ----------

TEST(OfferTodaysTest, AsksWhenTodayMissing) {
    ReefLog log;
    EXPECT_TRUE(contains(offer(log, "n\n", "2026-10-05"), "No test logged for today"));
}

TEST(OfferTodaysTest, SilentWhenTodayLogged) {
    ReefLog log;
    run(log, "4\n\n\n\n" + kHealthyValues + "0\n", "2026-10-05");
    EXPECT_EQ(offer(log, "", "2026-10-05"), "");
}

TEST(OfferTodaysTest, YesAddsTodaysTest) {
    ReefLog log;
    offer(log, "y\n\n\n\n" + kHealthyValues, "2026-10-05");
    EXPECT_NE(log.findDay("2026-10-05"), nullptr);
}

TEST(OfferTodaysTest, NoLeavesLogEmpty) {
    ReefLog log;
    offer(log, "n\n", "2026-10-05");
    EXPECT_EQ(log.readingCount(), 0u);
}