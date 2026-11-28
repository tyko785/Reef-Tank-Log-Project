#include <gtest/gtest.h>
#include "Reading.hpp"
#include "DateUtil.hpp"

// ---------- DateUtil ----------

TEST(IsValidDate, AcceptsIsoDate) { EXPECT_TRUE(isValidDate("2026-10-01")); }
TEST(IsValidDate, RejectsSlashFormat) { EXPECT_FALSE(isValidDate("10/01/2026")); }
TEST(IsValidDate, RejectsMonth13) { EXPECT_FALSE(isValidDate("2026-13-01")); }
TEST(IsValidDate, RejectsApril31) { EXPECT_FALSE(isValidDate("2026-04-31")); }
TEST(IsValidDate, AcceptsLeapDay) { EXPECT_TRUE(isValidDate("2028-02-29")); }
TEST(IsValidDate, RejectsNonLeapFeb29) { EXPECT_FALSE(isValidDate("2026-02-29")); }
TEST(IsValidDate, RejectsEmpty) { EXPECT_FALSE(isValidDate("")); }

TEST(IsValidTime, AcceptsMorningTest) { EXPECT_TRUE(isValidTime("08:00")); }
TEST(IsValidTime, RejectsHour24) { EXPECT_FALSE(isValidTime("24:00")); }
TEST(IsValidTime, RejectsMissingColon) { EXPECT_FALSE(isValidTime("0800")); }

TEST(DayNumber, EpochIsZero) { EXPECT_EQ(dayNumber("1970-01-01"), 0); }
TEST(DayNumber, ConsecutiveDaysDifferByOne) {
    EXPECT_EQ(dayNumber("2026-10-02") - dayNumber("2026-10-01"), 1);
}
TEST(DayNumber, CrossesMonthBoundary) {
    EXPECT_EQ(dayNumber("2026-11-01") - dayNumber("2026-10-31"), 1);
}
TEST(DayNumber, CrossesLeapDay) {
    EXPECT_EQ(dayNumber("2028-03-01") - dayNumber("2028-02-28"), 2);
}

TEST(TodayIso, IsValidDate) { EXPECT_TRUE(isValidDate(todayIso())); }

// ---------- Reading field access ----------

TEST(ParamAt, IndexThreeIsAlk) { EXPECT_EQ(paramAt(3), Param::Alk); }

TEST(ValueOf, ReadsByParam) {
    Reading r; r.calcium = 430;
    EXPECT_DOUBLE_EQ(valueOf(r, Param::Calcium), 430);
}
TEST(SetValue, WritesByParam) {
    Reading r; setValue(r, Param::Nitrate, 5.5);
    EXPECT_DOUBLE_EQ(r.nitrate, 5.5);
}
TEST(NameOf, NamesAlkalinity) { EXPECT_EQ(nameOf(Param::Alk), "Alk (dKH)"); }