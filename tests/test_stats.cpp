#include <gtest/gtest.h>
#include "Stats.hpp"

namespace {
Reading withAlk(double alk) {
    return Reading{"2026-10-01", "08:00", "JBJ65", 78.0, 1.025, 8.15, alk, 420, 1340, 8.0, 0.05};
}
}  // namespace

TEST(ComputeStats, EmptyListIsNullopt) {
    EXPECT_FALSE(computeStats({}, Param::Alk).has_value());
}

TEST(ComputeStats, FindsMinimum) {
    EXPECT_DOUBLE_EQ(computeStats({withAlk(8.0), withAlk(9.0)}, Param::Alk)->min, 8.0);
}

TEST(ComputeStats, FindsMaximum) {
    EXPECT_DOUBLE_EQ(computeStats({withAlk(8.0), withAlk(9.0)}, Param::Alk)->max, 9.0);
}

TEST(ComputeStats, ComputesAverage) {
    EXPECT_DOUBLE_EQ(computeStats({withAlk(8.0), withAlk(9.0)}, Param::Alk)->avg, 8.5);
}

TEST(ComputeStats, CountsReadings) {
    EXPECT_EQ(computeStats({withAlk(8.5), withAlk(8.5)}, Param::Alk)->count, 2u);
}

TEST(ComputeStats, SingleReadingIsItsOwnAverage) {
    EXPECT_DOUBLE_EQ(computeStats({withAlk(7.7)}, Param::Alk)->avg, 7.7);
}