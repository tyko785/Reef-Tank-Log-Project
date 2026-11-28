#include <gtest/gtest.h>
#include "Reading.hpp"
#include "CsvParser.hpp"

namespace {
const std::string kGood = "2026-10-01,08:00,JBJ65,78.3,1.025,8.20,8.6,430,1357,9.6,0.05";
}

// ---------- splitCsv / toNumber ----------

TEST(SplitCsv, SplitsOnCommas) { EXPECT_EQ(splitCsv("a,b,c").size(), 3u); }
TEST(SplitCsv, StripsWindowsCarriageReturn) { EXPECT_EQ(splitCsv("a,b\r").back(), "b"); }

TEST(ToNumber, ParsesDecimal) { EXPECT_DOUBLE_EQ(*toNumber("8.6"), 8.6); }
TEST(ToNumber, RejectsText) { EXPECT_FALSE(toNumber("abc").has_value()); }
TEST(ToNumber, RejectsTrailingJunk) { EXPECT_FALSE(toNumber("8.6x").has_value()); }
TEST(ToNumber, RejectsEmpty) { EXPECT_FALSE(toNumber("").has_value()); }
TEST(ToNumber, RejectsNan) { EXPECT_FALSE(toNumber("nan").has_value()); }

// ---------- isPlausible ----------

TEST(IsPlausible, AcceptsHealthyReading) {
    Reading r{"2026-10-01", "08:00", "JBJ65", 78, 1.025, 8.2, 8.6, 430, 1357, 9.6, 0.05};
    EXPECT_TRUE(isPlausible(r));
}
TEST(IsPlausible, RejectsSalinityOffScale) {
    Reading r{"2026-10-01", "08:00", "JBJ65", 78, 3.0, 8.2, 8.6, 430, 1357, 9.6, 0.05};
    EXPECT_FALSE(isPlausible(r));
}
TEST(IsPlausible, RejectsPhAbove14) {
    Reading r{"2026-10-01", "08:00", "JBJ65", 78, 1.025, 15, 8.6, 430, 1357, 9.6, 0.05};
    EXPECT_FALSE(isPlausible(r));
}
TEST(IsPlausible, RejectsNegativePhosphate) {
    Reading r{"2026-10-01", "08:00", "JBJ65", 78, 1.025, 8.2, 8.6, 430, 1357, 9.6, -0.01};
    EXPECT_FALSE(isPlausible(r));
}

// ---------- parseReading ----------

TEST(ParseReading, AcceptsValidRow) { EXPECT_TRUE(parseReading(kGood).has_value()); }
TEST(ParseReading, ReadsDate) { EXPECT_EQ(parseReading(kGood)->date, "2026-10-01"); }
TEST(ParseReading, ReadsTime) { EXPECT_EQ(parseReading(kGood)->time, "08:00"); }
TEST(ParseReading, ReadsAlkalinity) { EXPECT_DOUBLE_EQ(parseReading(kGood)->alk, 8.6); }
TEST(ParseReading, ReadsLastColumn) { EXPECT_DOUBLE_EQ(parseReading(kGood)->phosphate, 0.05); }

TEST(ParseReading, RejectsMissingColumn) {
    EXPECT_FALSE(parseReading("2026-10-01,08:00,JBJ65,78.3,1.025,8.2,8.6,430,1357,9.6").has_value());
}
TEST(ParseReading, RejectsBadDate) {
    EXPECT_FALSE(parseReading("2026-10-32,08:00,JBJ65,78.3,1.025,8.2,8.6,430,1357,9.6,0.05").has_value());
}
TEST(ParseReading, RejectsNonNumericField) {
    EXPECT_FALSE(parseReading("2026-10-01,08:00,JBJ65,78.3,1.025,8.2,high,430,1357,9.6,0.05").has_value());
}
TEST(ParseReading, RejectsNegativeNitrate) {
    EXPECT_FALSE(parseReading("2026-10-01,08:00,JBJ65,78.3,1.025,8.2,8.6,430,1357,-1,0.05").has_value());
}
TEST(ParseReading, RejectsImpossibleSalinity) {
    EXPECT_FALSE(parseReading("2026-10-01,08:00,JBJ65,78.3,3.0,8.2,8.6,430,1357,9.6,0.05").has_value());
}
TEST(ParseReading, RejectsEmptyTank) {
    EXPECT_FALSE(parseReading("2026-10-01,08:00,,78.3,1.025,8.2,8.6,430,1357,9.6,0.05").has_value());
}

TEST(IsHeader, DetectsHeaderLine) { EXPECT_TRUE(isHeader("date,time,tank,temp_f")); }
TEST(IsHeader, DataRowIsNotHeader) { EXPECT_FALSE(isHeader(kGood)); }