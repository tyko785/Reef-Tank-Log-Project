#include <gtest/gtest.h>
#include "DayChain.hpp"

namespace {
Reading at(const std::string& time, double nitrate = 5.0) {
    Reading r;
    r.date = "2026-10-21";
    r.time = time;
    r.nitrate = nitrate;
    return r;
}
}  // namespace

TEST(DayChain, StartsEmpty) {
    DayChain c;
    EXPECT_TRUE(c.empty());
}

TEST(DayChain, LatestOfEmptyIsNull) {
    DayChain c;
    EXPECT_EQ(c.latest(), nullptr);
}

TEST(DayChain, InsertIncreasesSize) {
    DayChain c;
    c.insert(at("08:00"));
    EXPECT_EQ(c.size(), 1u);
}

TEST(DayChain, RetestIsChained) {
    DayChain c;
    c.insert(at("08:00"));
    c.insert(at("14:00"));
    EXPECT_EQ(c.size(), 2u);
}

TEST(DayChain, LatestIsNewestTime) {
    DayChain c;
    c.insert(at("08:00"));
    c.insert(at("14:00"));
    EXPECT_EQ(c.latest()->time, "14:00");
}

TEST(DayChain, OutOfOrderInsertKeepsNewestAtHead) {
    DayChain c;
    c.insert(at("14:00"));
    c.insert(at("08:00"));
    EXPECT_EQ(c.latest()->time, "14:00");
}

TEST(DayChain, RejectsDuplicateTime) {
    DayChain c;
    c.insert(at("08:00"));
    EXPECT_FALSE(c.insert(at("08:00")));
}

TEST(DayChain, DuplicateDoesNotChangeSize) {
    DayChain c;
    c.insert(at("08:00"));
    c.insert(at("08:00"));
    EXPECT_EQ(c.size(), 1u);
}

TEST(DayChain, OldestFirstIsChronological) {
    DayChain c;
    c.insert(at("14:00"));
    c.insert(at("08:00"));
    EXPECT_EQ(c.oldestFirst().front().time, "08:00");
}

TEST(DayChain, ReplaceUpdatesMatchingTime) {
    DayChain c;
    c.insert(at("08:00", 0.5));
    c.replace(at("08:00", 4.0));
    EXPECT_DOUBLE_EQ(c.latest()->nitrate, 4.0);
}

TEST(DayChain, ReplaceMissingTimeFails) {
    DayChain c;
    c.insert(at("08:00"));
    EXPECT_FALSE(c.replace(at("14:00")));
}

TEST(DayChain, ClearEmptiesChain) {
    DayChain c;
    c.insert(at("08:00"));
    c.clear();
    EXPECT_TRUE(c.empty());
}