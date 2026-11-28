#pragma once
#include <optional>
#include <string>
#include <vector>
#include "Reading.hpp"

constexpr size_t kCsvColumns = 11;  // date,time,tank + 8 parameters

// Splits one CSV line on commas. Strips a trailing '\r' (Windows line endings).
std::vector<std::string> splitCsv(const std::string& line);

// Parses a whole field as a number; nullopt for empty, text, or trailing junk.
std::optional<double> toNumber(const std::string& field);

// True if no value is physically impossible (negative ppm, salinity off scale...).
bool isPlausible(const Reading& r);

// Full row -> Reading, or nullopt if any column is missing, malformed, or impossible.
std::optional<Reading> parseReading(const std::string& line);

// True for the column-header line.
bool isHeader(const std::string& line);