#pragma once
#include <string>
#include <vector>
#include "Reading.hpp"

// Column titles, aligned with formatRow.
std::string formatHeader();

// One reading as an aligned row, each parameter at its usual precision.
std::string formatRow(const Reading& r);

// Header, divider, and one row per reading, or a "no tests" message if empty.
std::string formatTable(const std::vector<Reading>& rows);