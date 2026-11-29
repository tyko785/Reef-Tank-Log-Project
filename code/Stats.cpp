#include "Stats.hpp"
#include <algorithm>
#include <utility>

namespace {
double sumOf(const std::vector<Reading>& rows, Param p) {
    double sum = 0;
    for (const Reading& r : rows) sum += valueOf(r, p);
    return sum;
}

std::pair<double, double> minMaxOf(const std::vector<Reading>& rows, Param p) {
    auto byParam = [p](const Reading& a, const Reading& b) { return valueOf(a, p) < valueOf(b, p); };
    auto [lo, hi] = std::minmax_element(rows.begin(), rows.end(), byParam);
    return {valueOf(*lo, p), valueOf(*hi, p)};
}
}  // namespace

std::optional<ParamStats> computeStats(const std::vector<Reading>& rows, Param p) {
    if (rows.empty()) return std::nullopt;
    auto [lo, hi] = minMaxOf(rows, p);
    const double avg = sumOf(rows, p) / static_cast<double>(rows.size());
    return ParamStats{lo, hi, avg, rows.size()};
}