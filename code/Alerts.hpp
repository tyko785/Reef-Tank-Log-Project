#pragma once
#include <optional>
#include <string>
#include <vector>
#include "Reading.hpp"

struct TargetRange {
    double low;
    double high;
};

struct Alert {
    std::string date;
    std::string time;
    Param param;
    double value;
    bool isLow;  // false = above the target range
};

struct Swing {
    std::string date;  // the day the change showed up
    double change;     // dKH vs the previous day (signed)
};

struct DoseCommand {
    std::string product;  // Brightwell Aquatics additive
    Param param;
    double ml;            // amount to dose today
    double raiseBy;       // expected rise in the parameter from this dose
    bool capped;          // true if limited by the label's daily maximum
};

// Healthy reef target range for a parameter.
TargetRange targetFor(Param p);

// Every out-of-range parameter in one reading.
std::vector<Alert> checkReading(const Reading& r);

// Out-of-range alerts across a list of readings, in list order.
std::vector<Alert> findAlerts(const std::vector<Reading>& rows);

// Day-to-day alkalinity changes larger than `threshold` dKH (expects one reading per day).
std::vector<Swing> findAlkSwings(const std::vector<Reading>& daily, double threshold = 1.0);

// Brightwell Aquatics doses (mL) for a tank of `gallons` US gallons. A product is
// dosed when its parameter is below Brightwell's maintenance range; the dose aims
// for the middle of that range, capped at the label's daily maximum.
std::vector<DoseCommand> dosingFor(const Reading& r, double gallons);

std::string describe(const Alert& a);
std::string describe(const Swing& s);
std::string describe(const DoseCommand& d);