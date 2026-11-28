#include "CsvParser.hpp"
#include <cmath>
#include <sstream>
#include "DateUtil.hpp"

namespace {
bool between(double v, double lo, double hi) {
    return v >= lo && v <= hi;
}

bool hasNegativeChemistry(const Reading& r) {
    return r.alk < 0 || r.calcium < 0 || r.magnesium < 0 || r.nitrate < 0 || r.phosphate < 0;
}

bool hasValidKeys(const std::vector<std::string>& f) {
    return f.size() == kCsvColumns && isValidDate(f[0]) && isValidTime(f[1]) && !f[2].empty();
}

bool parseParams(const std::vector<std::string>& f, Reading& r) {
    for (int i = 0; i < kParamCount; ++i) {
        std::optional<double> v = toNumber(f[3 + i]);
        if (!v) return false;
        setValue(r, paramAt(i), *v);
    }
    return true;
}
}  // namespace

std::vector<std::string> splitCsv(const std::string& line) {
    std::string clean = (!line.empty() && line.back() == '\r') ? line.substr(0, line.size() - 1) : line;
    std::vector<std::string> fields;
    std::stringstream ss(clean);
    for (std::string field; std::getline(ss, field, ',');) fields.push_back(field);
    return fields;
}

std::optional<double> toNumber(const std::string& field) {
    try {
        size_t used = 0;
        double v = std::stod(field, &used);
        bool whole = used == field.size() && std::isfinite(v);  // rejects "8x", "nan", "inf"
        return whole ? std::optional<double>(v) : std::nullopt;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

bool isPlausible(const Reading& r) {
    return between(r.salinity, 1.000, 1.040) && between(r.ph, 0, 14) &&
           between(r.temp, 50, 100) && !hasNegativeChemistry(r);
}

std::optional<Reading> parseReading(const std::string& line) {
    std::vector<std::string> f = splitCsv(line);
    if (!hasValidKeys(f)) return std::nullopt;
    Reading r{f[0], f[1], f[2]};
    if (!parseParams(f, r) || !isPlausible(r)) return std::nullopt;
    return r;
}

bool isHeader(const std::string& line) {
    return line.rfind("date,", 0) == 0;
}