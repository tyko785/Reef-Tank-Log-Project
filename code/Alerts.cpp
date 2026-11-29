#include "Alerts.hpp"
#include <cmath>
#include <iomanip>
#include <sstream>

namespace {
// Target ranges in Param order: temp, salinity, pH, alk, Ca, Mg, NO3, PO4.
constexpr TargetRange kTargets[kParamCount] = {
    {76, 80}, {1.024, 1.026}, {7.9, 8.4}, {7, 11},
    {380, 450}, {1250, 1400}, {2, 20}, {0.02, 0.10}};

// Brightwell Aquatics label figures (US gallons):
//   perMlPerGal - rise in the parameter from 1 mL in 1 gallon
//   low / high  - Brightwell's maintenance range for the product
//   maxMlPerGal - label's maximum daily rate (0 = no daily maximum on the label)
struct Product {
    Param param;
    const char* name;
    double perMlPerGal;
    double low;
    double high;
    double maxMlPerGal;
};
const Product kProducts[] = {
    {Param::Alk, "Brightwell Reef Code B", 2.22, 7, 12, 0.5},         // 5 mL / 10 gal daily max
    {Param::Calcium, "Brightwell Reef Code A", 16, 412, 450, 0.5},    // 5 mL / 10 gal daily max
    {Param::Magnesium, "Brightwell Magnesion", 26, 1290, 1320, 0.5},  // 10 mL / 20 gal daily max
    {Param::Nitrate, "Brightwell NeoNitro", 5, 3, 5, 0}};

std::optional<Alert> checkParam(const Reading& r, Param p) {
    const double v = valueOf(r, p);
    const TargetRange t = targetFor(p);
    if (v >= t.low && v <= t.high) return std::nullopt;
    return Alert{r.date, r.time, p, v, v < t.low};
}

DoseCommand doseFor(const Product& p, double value, double gallons) {
    const double needed = ((p.low + p.high) / 2.0 - value) / p.perMlPerGal * gallons;
    const double cap = p.maxMlPerGal * gallons;
    const bool capped = cap > 0 && needed > cap;
    const double ml = capped ? cap : needed;
    return {p.name, p.param, ml, ml * p.perMlPerGal / gallons, capped};
}
}  // namespace

TargetRange targetFor(Param p) {
    return kTargets[static_cast<int>(p)];
}

std::vector<Alert> checkReading(const Reading& r) {
    std::vector<Alert> alerts;
    for (int i = 0; i < kParamCount; ++i)
        if (auto a = checkParam(r, paramAt(i))) alerts.push_back(*a);
    return alerts;
}

std::vector<Alert> findAlerts(const std::vector<Reading>& rows) {
    std::vector<Alert> all;
    for (const Reading& r : rows)
        for (const Alert& a : checkReading(r)) all.push_back(a);
    return all;
}

std::vector<Swing> findAlkSwings(const std::vector<Reading>& daily, double threshold) {
    std::vector<Swing> swings;
    for (size_t i = 1; i < daily.size(); ++i) {
        const double change = daily[i].alk - daily[i - 1].alk;
        if (std::fabs(change) > threshold) swings.push_back({daily[i].date, change});
    }
    return swings;
}

std::vector<DoseCommand> dosingFor(const Reading& r, double gallons) {
    std::vector<DoseCommand> doses;
    for (const Product& p : kProducts) {
        const double v = valueOf(r, p.param);
        if (gallons > 0 && v < p.low) doses.push_back(doseFor(p, v, gallons));
    }
    return doses;
}

std::string describe(const Alert& a) {
    std::ostringstream out;
    out << a.date << ' ' << a.time << "  " << nameOf(a.param) << ' ' << a.value
        << (a.isLow ? "  LOW" : "  HIGH");
    return out.str();
}

std::string describe(const Swing& s) {
    std::ostringstream out;
    out << s.date << "  Alk swing " << std::showpos << s.change << " dKH vs previous day";
    return out.str();
}

std::string describe(const DoseCommand& d) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << d.product << ": dose " << d.ml << " mL (raises "
        << nameOf(d.param) << " ~" << std::setprecision(2) << d.raiseBy << ")";
    if (d.capped) out << " - label daily max; retest and dose again tomorrow";
    return out.str();
}