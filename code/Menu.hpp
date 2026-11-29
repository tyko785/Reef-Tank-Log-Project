#pragma once
#include <iosfwd>
#include <string>
#include "ReefLog.hpp"

// Everything a menu action needs. Streams are injected so tests can script input.
struct Session {
    ReefLog& log;
    std::istream& in;
    std::ostream& out;
    std::string dataPath;  // default save location
    double gallons = 65;   // tank water volume (US gallons) for dosing
    std::string today;     // YYYY-MM-DD, default date for new tests ("" = none)
    std::string tank = "JBJ65";
    bool autosave = false; // write every change back to dataPath
};

// Shows the menu and runs actions until the user enters 0 or input ends.
void runMenu(Session& s);

// If today has no test yet, asks whether to enter today's 08:00 test now.
void offerTodaysTest(Session& s);