#include <iostream>
#include "CsvParser.hpp"
#include "DateUtil.hpp"
#include "Loader.hpp"
#include "Menu.hpp"

namespace {
// Second argument is the tank's water volume in US gallons (default 65).
double gallonsArg(int argc, char* argv[]) {
    std::optional<double> gallons = argc > 2 ? toNumber(argv[2]) : std::nullopt;
    return (gallons && *gallons > 0) ? *gallons : 65.0;
}

// Loads the CSV and reports the counts. False if the file can't be opened.
bool loadAndReport(const std::string& path, ReefLog& log) {
    std::optional<LoadResult> loaded = loadFromFile(path, log);
    if (!loaded) std::cerr << "Could not open " << path << '\n';
    else std::cout << "Loaded " << loaded->accepted << " readings (" << loaded->rejected
                   << " rejected) from " << path << '\n';
    return loaded.has_value();
}
}  // namespace

int main(int argc, char* argv[]) {
    const std::string path = argc > 1 ? argv[1] : "data/water_tests.csv";
    ReefLog log;
    if (!loadAndReport(path, log)) return 1;
    Session session{log, std::cin, std::cout, path, gallonsArg(argc, argv), todayIso()};
    session.autosave = true;
    std::cout << "Dosing for " << session.gallons << " US gallons. Changes save to " << path << ".\n";
    offerTodaysTest(session);
    runMenu(session);
    return 0;
}