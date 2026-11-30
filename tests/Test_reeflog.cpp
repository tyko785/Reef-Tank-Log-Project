#include <gtest/gtest.h>
#include "ReefLog.hpp"

namespace {
Reading test(const std::string& date, const std::string& time = "08:00", double alk = 8.5) {
    Reading r;
    r.date = date;
    r.time = time;
    r.alk = alk;
    return r;
}
}  // namespace

// ---------- insert ----------

TEST(ReefLogInsert, FirstReadingIsNewDay) {
    ReefLog log(5);
    EXPECT_EQ(log.insert(test("2026-10-01")), InsertResult::NewDay);
}

TEST(ReefLogInsert, SameDayDifferentTimeIsRetest) {
    ReefLog log(5);
    log.insert(test("2026-10-01"));
    EXPECT_EQ(log.insert(test("2026-10-01", "14:00")), InsertResult::Retest);
}

TEST(ReefLogInsert, SameDateAndTimeIsDuplicate) {
    ReefLog log(5);
    log.insert(test("2026-10-01"));
    EXPECT_EQ(log.insert(test("2026-10-01")), InsertResult::Duplicate);
}

TEST(ReefLogInsert, OlderThanAllWhenFullIsTooOld) {
    ReefLog log(3);
    for (const char* d : {"2026-10-10", "2026-10-11", "2026-10-12"}) log.insert(test(d));
    EXPECT_EQ(log.insert(test("2026-10-05")), InsertResult::TooOld);
}

TEST(ReefLogInsert, OldestDateStillInWindowIsAccepted) {
    ReefLog log(5);
    log.insert(test("2026-10-10"));
    EXPECT_EQ(log.insert(test("2026-10-06")), InsertResult::NewDay);
}

TEST(ReefLogInsert, RetestIncreasesReadingCount) {
    ReefLog log(5);
    log.insert(test("2026-10-01"));
    log.insert(test("2026-10-01", "14:00"));
    EXPECT_EQ(log.readingCount(), 2u);
}

TEST(ReefLogInsert, RetestDoesNotIncreaseDayCount) {
    ReefLog log(5);
    log.insert(test("2026-10-01"));
    log.insert(test("2026-10-01", "14:00"));
    EXPECT_EQ(log.dayCount(), 1u);
}

// ---------- circular wraparound ----------

TEST(ReefLogWrap, NewDayEvictsOldestWhenFull) {
    ReefLog log(3);
    for (const char* d : {"2026-10-01", "2026-10-02", "2026-10-03", "2026-10-04"}) log.insert(test(d));
    EXPECT_EQ(log.findDay("2026-10-01"), nullptr);
}

TEST(ReefLogWrap, DayCountCapsAtCapacity) {
    ReefLog log(3);
    for (const char* d : {"2026-10-01", "2026-10-02", "2026-10-03", "2026-10-04"}) log.insert(test(d));
    EXPECT_EQ(log.dayCount(), 3u);
}

TEST(ReefLogWrap, NewestDayIsKeptAfterWrap) {
    ReefLog log(3);
    for (const char* d : {"2026-10-01", "2026-10-02", "2026-10-03", "2026-10-04"}) log.insert(test(d));
    EXPECT_NE(log.findDay("2026-10-04"), nullptr);
}

TEST(ReefLogWrap, GapBetweenTestsKeepsOldDays) {
    ReefLog log(3);
    log.insert(test("2026-10-01"));
    log.insert(test("2026-11-30"));
    EXPECT_EQ(log.dayCount(), 2u);
}

TEST(ReefLogWrap, FullBufferEvictsOldestAcrossGap) {
    ReefLog log(3);
    for (const char* d : {"2026-10-01", "2026-10-02", "2026-11-30", "2026-12-01"}) log.insert(test(d));
    EXPECT_EQ(log.latestPerDay().front().date, "2026-10-02");
}

TEST(ReefLogWrap, OutOfOrderDayIsKeptSorted) {
    ReefLog log(5);
    for (const char* d : {"2026-10-01", "2026-10-03", "2026-10-02"}) log.insert(test(d));
    EXPECT_EQ(log.latestPerDay()[1].date, "2026-10-02");
}

// ---------- find ----------

TEST(ReefLogFind, FindsInsertedDay) {
    ReefLog log(5);
    log.insert(test("2026-10-01"));
    EXPECT_NE(log.findDay("2026-10-01"), nullptr);
}

TEST(ReefLogFind, MissingDayIsNull) {
    ReefLog log(5);
    log.insert(test("2026-10-01"));
    EXPECT_EQ(log.findDay("2026-10-02"), nullptr);
}

TEST(ReefLogFind, EmptyLogFindsNothing) {
    ReefLog log(5);
    EXPECT_EQ(log.findDay("2026-10-01"), nullptr);
}

TEST(ReefLogFind, LatestIsRetest) {
    ReefLog log(5);
    log.insert(test("2026-10-01", "08:00", 7.0));
    log.insert(test("2026-10-01", "14:00", 8.0));
    EXPECT_DOUBLE_EQ(log.findDay("2026-10-01")->latest()->alk, 8.0);
}

// ---------- update / remove ----------

TEST(ReefLogUpdate, ReplacesMatchingReading) {
    ReefLog log(5);
    log.insert(test("2026-10-01", "08:00", 7.0));
    log.update(test("2026-10-01", "08:00", 9.0));
    EXPECT_DOUBLE_EQ(log.findDay("2026-10-01")->latest()->alk, 9.0);
}

TEST(ReefLogUpdate, MissingDayFails) {
    ReefLog log(5);
    EXPECT_FALSE(log.update(test("2026-10-01")));
}

TEST(ReefLogRemove, RemovedDayIsGone) {
    ReefLog log(5);
    log.insert(test("2026-10-01"));
    log.removeDay("2026-10-01");
    EXPECT_EQ(log.findDay("2026-10-01"), nullptr);
}

TEST(ReefLogRemove, MissingDayFails) {
    ReefLog log(5);
    EXPECT_FALSE(log.removeDay("2026-10-01"));
}

TEST(ReefLogRemove, RemovingMiddleDayKeepsOrder) {
    ReefLog log(5);
    for (const char* d : {"2026-10-01", "2026-10-02", "2026-10-03"}) log.insert(test(d));
    log.removeDay("2026-10-02");
    EXPECT_EQ(log.latestPerDay()[1].date, "2026-10-03");
}

TEST(ReefLogRemove, DayCanBeReAddedAsNewDay) {
    ReefLog log(5);
    log.insert(test("2026-10-01"));
    log.removeDay("2026-10-01");
    EXPECT_EQ(log.insert(test("2026-10-01")), InsertResult::NewDay);
}

// ---------- traversal ----------

TEST(ReefLogTraverse, LatestPerDayIsChronological) {
    ReefLog log(5);
    log.insert(test("2026-10-03"));
    log.insert(test("2026-10-01"));
    EXPECT_EQ(log.latestPerDay().front().date, "2026-10-01");
}

TEST(ReefLogTraverse, LatestPerDaySkipsEarlierRetests) {
    ReefLog log(5);
    log.insert(test("2026-10-01"));
    log.insert(test("2026-10-01", "14:00"));
    EXPECT_EQ(log.latestPerDay().size(), 1u);
}

TEST(ReefLogTraverse, AllReadingsIncludesRetests) {
    ReefLog log(5);
    log.insert(test("2026-10-01"));
    log.insert(test("2026-10-01", "14:00"));
    EXPECT_EQ(log.allReadings().size(), 2u);
}

TEST(ReefLogTraverse, EmptyLogHasNoReadings) {
    ReefLog log(5);
    EXPECT_TRUE(log.allReadings().empty());
}

TEST(ReefLogRange, IncludesBothEndpoints) {
    ReefLog log(10);
    for (const char* d : {"2026-10-01", "2026-10-02", "2026-10-03", "2026-10-04"}) log.insert(test(d));
    EXPECT_EQ(log.latestInRange("2026-10-02", "2026-10-03").size(), 2u);
}

TEST(ReefLogRange, ReversedRangeIsEmpty) {
    ReefLog log(10);
    log.insert(test("2026-10-02"));
    EXPECT_TRUE(log.latestInRange("2026-10-03", "2026-10-01").empty());
}