#pragma once
#include <string>

// One water test: everything measured at one date and time.
struct Reading {
    std::string date;   // YYYY-MM-DD
    std::string time;   // HH:MM (08:00 = scheduled daily test)
    std::string tank;
    double temp = 0;       // degrees F
    double salinity = 0;   // specific gravity
    double ph = 0;
    double alk = 0;        // dKH
    double calcium = 0;    // ppm
    double magnesium = 0;  // ppm
    double nitrate = 0;    // ppm
    double phosphate = 0;  // ppm
};

// The measured parameters, in CSV column order.
enum class Param { Temp, Salinity, Ph, Alk, Calcium, Magnesium, Nitrate, Phosphate };
constexpr int kParamCount = 8;

Param paramAt(int index);
double valueOf(const Reading& r, Param p);
void setValue(Reading& r, Param p, double value);
std::string nameOf(Param p);