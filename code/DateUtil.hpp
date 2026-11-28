#pragma once
#include <string>

// True for a real calendar date in YYYY-MM-DD form (leap years respected).
bool isValidDate(const std::string& s);

// True for a 24-hour time in HH:MM form.
bool isValidTime(const std::string& s);

// Days since 1970-01-01 for a valid YYYY-MM-DD date. Consecutive dates differ by 1.
long dayNumber(const std::string& date);

// Today's local date as YYYY-MM-DD.
std::string todayIso();