#include "Reading.hpp"

namespace {
// Member pointers in Param order, so a Param can index straight into a Reading.
constexpr double Reading::*kFields[kParamCount] = {
    &Reading::temp, &Reading::salinity, &Reading::ph, &Reading::alk,
    &Reading::calcium, &Reading::magnesium, &Reading::nitrate, &Reading::phosphate};

const char* kNames[kParamCount] = {
    "Temp (F)", "Salinity", "pH", "Alk (dKH)",
    "Calcium", "Magnesium", "Nitrate", "Phosphate"};
}  // namespace

Param paramAt(int index) {
    return static_cast<Param>(index);
}

double valueOf(const Reading& r, Param p) {
    return r.*kFields[static_cast<int>(p)];
}

void setValue(Reading& r, Param p, double value) {
    r.*kFields[static_cast<int>(p)] = value;
}

std::string nameOf(Param p) {
    return kNames[static_cast<int>(p)];
}