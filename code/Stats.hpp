#pragma once
#include <optional>
#include <vector>
#include "Reading.hpp"

struct ParamStats {
    double min = 0;
    double max = 0;
    double avg = 0;
    size_t count = 0;
};

// Min / max / average of one parameter. nullopt for an empty list (no divide by zero).
std::optional<ParamStats> computeStats(const std::vector<Reading>& rows, Param p);