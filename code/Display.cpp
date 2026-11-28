#include "Display.hpp"
#include <iomanip>
#include <sstream>

namespace {
constexpr int kDateWidth = 12;
constexpr int kTimeWidth = 7;
constexpr int kCellWidth = 11;
// Decimal places per Param: temp, salinity, pH, alk, Ca, Mg, NO3, PO4.
constexpr int kPrecision[kParamCount] = {1, 3, 2, 1, 0, 0, 1, 2};

std::string cell(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << std::setw(kCellWidth) << value;
    return out.str();
}

void writeKeys(std::ostringstream& out, const std::string& date, const std::string& time) {
    out << std::left << std::setw(kDateWidth) << date << std::setw(kTimeWidth) << time << std::right;
}
}  // namespace

std::string formatHeader() {
    std::ostringstream out;
    writeKeys(out, "Date", "Time");
    for (int i = 0; i < kParamCount; ++i) out << std::setw(kCellWidth) << nameOf(paramAt(i));
    return out.str();
}

std::string formatRow(const Reading& r) {
    std::ostringstream out;
    writeKeys(out, r.date, r.time);
    for (int i = 0; i < kParamCount; ++i) out << cell(valueOf(r, paramAt(i)), kPrecision[i]);
    return out.str();
}

std::string formatTable(const std::vector<Reading>& rows) {
    if (rows.empty()) return "No tests to display.\n";
    const std::string header = formatHeader();
    std::string table = header + "\n" + std::string(header.size(), '-') + "\n";
    for (const Reading& r : rows) table += formatRow(r) + "\n";
    return table;
}