#include <gtest/gtest.h>
#include "Alerts.hpp"
#include "Loader.hpp"

namespace {
// A reading with every parameter in the middle of its target range.
Reading healthy(const std::string& date = "2026-10-01", double alk = 8.5) {
    Reading r{date, "08:00", "JBJ65", 78.0, 1.025, 8.15, alk, 420, 1340, 8.0, 0.05};
    return r;
}

ReefLog projectLog() {
    ReefLog log;
    loadFromFile(std::string(TEST_DATA_DIR) + "/water_tests_snapshot.csv", log);
    return log;
}
}  // namespace

// ---------- target ranges ----------

TEST(TargetFor, AlkLowIs7) { EXPECT_DOUBLE_EQ(targetFor(Param::Alk).low, 7.0); }
TEST(TargetFor, AlkHighIs11) { EXPECT_DOUBLE_EQ(targetFor(Param::Alk).high, 11.0); }

// ---------- alerts ----------

TEST(CheckReading, HealthyReadingHasNoAlerts) {
    EXPECT_TRUE(checkReading(healthy()).empty());
}

TEST(CheckReading, FlagsLowNitrate) {
    Reading r = healthy();
    r.nitrate = 0.5;
    EXPECT_EQ(checkReading(r).front().param, Param::Nitrate);
}

TEST(CheckReading, LowValueIsMarkedLow) {
    Reading r = healthy();
    r.nitrate = 0.5;
    EXPECT_TRUE(checkReading(r).front().isLow);
}

TEST(CheckReading, HighValueIsMarkedHigh) {
    Reading r = healthy();
    r.temp = 82.4;
    EXPECT_FALSE(checkReading(r).front().isLow);
}

TEST(CheckReading, ValueOnBoundaryIsInRange) {
    Reading r = healthy();
    r.alk = 7.0;
    EXPECT_TRUE(checkReading(r).empty());
}

TEST(FindAlerts, ProjectDataHasSixAlerts) {
    EXPECT_EQ(findAlerts(projectLog().allReadings()).size(), 6u);
}

// ---------- alk swings ----------

TEST(FindAlkSwings, SteadyAlkHasNoSwings) {
    EXPECT_TRUE(findAlkSwings({healthy("a", 8.5), healthy("b", 8.7)}).empty());
}

TEST(FindAlkSwings, DetectsRise) {
    EXPECT_EQ(findAlkSwings({healthy("a", 8.0), healthy("b", 9.5)}).size(), 1u);
}

TEST(FindAlkSwings, RecordsSignedChange) {
    EXPECT_DOUBLE_EQ(findAlkSwings({healthy("a", 9.5), healthy("b", 8.0)}).front().change, -1.5);
}

TEST(FindAlkSwings, ChangeEqualToThresholdIsNotSwing) {
    EXPECT_TRUE(findAlkSwings({healthy("a", 8.0), healthy("b", 9.0)}).empty());
}

TEST(FindAlkSwings, SingleReadingHasNoSwings) {
    EXPECT_TRUE(findAlkSwings({healthy()}).empty());
}

TEST(FindAlkSwings, ProjectDataSwingStartsOct13) {
    EXPECT_EQ(findAlkSwings(projectLog().latestPerDay()).front().date, "2026-10-13");
}

// ---------- dosing (Brightwell Aquatics) ----------

TEST(DosingFor, HealthyReadingNeedsNoDose) {
    EXPECT_TRUE(dosingFor(healthy(), 65).empty());
}

TEST(DosingFor, LowAlkUsesReefCodeB) {
    Reading r = healthy();
    r.alk = 6.5;
    EXPECT_EQ(dosingFor(r, 65).front().product, "Brightwell Reef Code B");
}

TEST(DosingFor, CalciumBelowBrightwellRangeUsesReefCodeA) {
    Reading r = healthy();
    r.calcium = 400;  // inside the alert range, but below Brightwell's 412-450
    EXPECT_EQ(dosingFor(r, 65).front().product, "Brightwell Reef Code A");
}

TEST(DosingFor, LowMagnesiumUsesMagnesion) {
    Reading r = healthy();
    r.magnesium = 1250;
    EXPECT_EQ(dosingFor(r, 65).front().product, "Brightwell Magnesion");
}

TEST(DosingFor, LowNitrateUsesNeoNitro) {
    Reading r = healthy();
    r.nitrate = 1.0;
    EXPECT_EQ(dosingFor(r, 65).front().product, "Brightwell NeoNitro");
}

TEST(DosingFor, NitrateDoseFollowsLabelRate) {
    Reading r = healthy();
    r.nitrate = 1.0;  // to mid-range 4 ppm: 3 ppm / 5 ppm per mL-gal * 65 gal = 39 mL
    EXPECT_NEAR(dosingFor(r, 65).front().ml, 39.0, 1e-9);
}

TEST(DosingFor, DoseScalesWithTankVolume) {
    Reading r = healthy();
    r.nitrate = 1.0;
    EXPECT_NEAR(dosingFor(r, 130).front().ml, 78.0, 1e-9);
}

TEST(DosingFor, NitrateDoseRaisesToMidRange) {
    Reading r = healthy();
    r.nitrate = 1.0;
    EXPECT_NEAR(dosingFor(r, 65).front().raiseBy, 3.0, 1e-9);
}

TEST(DosingFor, AlkDoseCappedAtLabelDailyMax) {
    Reading r = healthy();
    r.alk = 6.0;  // max 5 mL per 10 gal per day -> 32.5 mL for 65 gal
    EXPECT_DOUBLE_EQ(dosingFor(r, 65).front().ml, 32.5);
}

TEST(DosingFor, CappedDoseIsFlagged) {
    Reading r = healthy();
    r.alk = 6.0;
    EXPECT_TRUE(dosingFor(r, 65).front().capped);
}

TEST(DosingFor, NeoNitroIsNeverCapped) {
    Reading r = healthy();
    r.nitrate = 0.1;
    EXPECT_FALSE(dosingFor(r, 65).front().capped);
}

TEST(DosingFor, HighValueIsNotDosed) {
    Reading r = healthy();
    r.calcium = 500;
    EXPECT_TRUE(dosingFor(r, 65).empty());
}

TEST(DosingFor, LowSalinityHasNoProduct) {
    Reading r = healthy();
    r.salinity = 1.020;
    EXPECT_TRUE(dosingFor(r, 65).empty());
}

TEST(DosingFor, ZeroGallonsDosesNothing) {
    Reading r = healthy();
    r.nitrate = 1.0;
    EXPECT_TRUE(dosingFor(r, 0).empty());
}

// ---------- describe ----------

TEST(Describe, AlertNamesParameter) {
    Alert a{"2026-10-28", "08:00", Param::Salinity, 1.021, true};
    EXPECT_NE(describe(a).find("Salinity"), std::string::npos);
}

TEST(Describe, SwingShowsPlusSign) {
    EXPECT_NE(describe(Swing{"2026-10-13", 1.4}).find("+1.4"), std::string::npos);
}

TEST(Describe, DoseShowsMilliliters) {
    DoseCommand d{"Brightwell NeoNitro", Param::Nitrate, 39.0, 3.0, false};
    EXPECT_NE(describe(d).find("dose 39.0 mL"), std::string::npos);
}

TEST(Describe, CappedDoseSaysDoseAgainTomorrow) {
    DoseCommand d{"Brightwell Reef Code B", Param::Alk, 32.5, 1.11, true};
    EXPECT_NE(describe(d).find("dose again tomorrow"), std::string::npos);
}