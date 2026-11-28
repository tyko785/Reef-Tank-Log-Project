#include <gtest/gtest.h>
#include <algorithm>
#include "Display.hpp"

namespace {
Reading sample() {
    return Reading{"2026-10-01", "08:00", "JBJ65", 78, 1.025, 8.15, 8.6, 425, 1340, 9, 0.06};
}
}  // namespace

TEST(FormatHeader, NamesNitrateColumn) {
    EXPECT_NE(formatHeader().find("Nitrate"), std::string::npos);
}

TEST(FormatRow, StartsWithDate) {
    EXPECT_EQ(formatRow(sample()).rfind("2026-10-01", 0), 0u);
}

TEST(FormatRow, ShowsSalinityToThreeDecimals) {
    EXPECT_NE(formatRow(sample()).find("1.025"), std::string::npos);
}

TEST(FormatRow, AlignsWithHeaderWidth) {
    EXPECT_EQ(formatRow(sample()).size(), formatHeader().size());
}

TEST(FormatTable, EmptyShowsMessage) {
    EXPECT_EQ(formatTable({}), "No tests to display.\n");
}

TEST(FormatTable, HasHeaderDividerAndRows) {
    std::string table = formatTable({sample(), sample()});
    EXPECT_EQ(std::count(table.begin(), table.end(), '\n'), 4);
}