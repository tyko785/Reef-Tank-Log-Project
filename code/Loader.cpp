#include "Loader.hpp"
#include <fstream>
#include <sstream>
#include "CsvParser.hpp"

namespace {
const char* kHeader =
    "date,time,tank,temp_f,salinity_sg,ph,alk_dkh,calcium_ppm,magnesium_ppm,nitrate_ppm,phosphate_ppm";

bool isSkippable(const std::string& line) {
    return line.empty() || line == "\r" || isHeader(line);
}

bool wasStored(InsertResult result) {
    return result == InsertResult::NewDay || result == InsertResult::Retest;
}

void loadLine(const std::string& line, ReefLog& log, LoadResult& result) {
    std::optional<Reading> r = parseReading(line);
    bool stored = r && wasStored(log.insert(*r));
    ++(stored ? result.accepted : result.rejected);
}
}  // namespace

LoadResult loadFromStream(std::istream& in, ReefLog& log) {
    LoadResult result;
    for (std::string line; std::getline(in, line);)
        if (!isSkippable(line)) loadLine(line, log, result);
    return result;
}

std::optional<LoadResult> loadFromFile(const std::string& path, ReefLog& log) {
    std::ifstream in(path);
    if (!in) return std::nullopt;
    return loadFromStream(in, log);
}

std::string toCsvRow(const Reading& r) {
    std::ostringstream out;
    out << r.date << ',' << r.time << ',' << r.tank;
    for (int i = 0; i < kParamCount; ++i) out << ',' << valueOf(r, paramAt(i));
    return out.str();
}

void saveToStream(std::ostream& out, const ReefLog& log) {
    out << kHeader << '\n';
    for (const Reading& r : log.allReadings()) out << toCsvRow(r) << '\n';
}

bool saveToFile(const std::string& path, const ReefLog& log) {
    std::ofstream out(path);
    if (!out) return false;
    saveToStream(out, log);
    return static_cast<bool>(out);
}

bool appendToFile(const std::string& path, const Reading& r) {
    std::ofstream out(path, std::ios::app);
    if (!out) return false;
    out << toCsvRow(r) << '\n';
    return static_cast<bool>(out);
}