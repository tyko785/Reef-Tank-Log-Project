#pragma once
#include <iosfwd>
#include <optional>
#include <string>
#include "ReefLog.hpp"

struct LoadResult {
    size_t accepted = 0;  // new days + retests
    size_t rejected = 0;  // malformed, impossible, duplicate, or too old
};

// Reads CSV lines (header and blank lines skipped) into the log.
LoadResult loadFromStream(std::istream& in, ReefLog& log);

// Same, from a file. nullopt if the file can't be opened.
std::optional<LoadResult> loadFromFile(const std::string& path, ReefLog& log);

// One Reading as a CSV row in the same column order the loader reads.
std::string toCsvRow(const Reading& r);

// Writes a header plus every reading (retests included), oldest first.
void saveToStream(std::ostream& out, const ReefLog& log);
bool saveToFile(const std::string& path, const ReefLog& log);

// Adds one reading as a new last line of the CSV, leaving every existing line alone.
bool appendToFile(const std::string& path, const Reading& r);