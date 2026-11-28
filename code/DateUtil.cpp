#include "DateUtil.hpp"
#include <cctype>
#include <ctime>

namespace {
struct Ymd { int y, m, d; };

bool isDigits(const std::string& s, size_t from, size_t len) {
    for (size_t i = from; i < from + len; ++i)
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    return true;
}

bool hasDateShape(const std::string& s) {
    return s.size() == 10 && s[4] == '-' && s[7] == '-' &&
           isDigits(s, 0, 4) && isDigits(s, 5, 2) && isDigits(s, 8, 2);
}

bool isLeap(int y) {
    return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

int daysInMonth(int y, int m) {
    static const int kDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (m == 2 && isLeap(y)) ? 29 : kDays[m - 1];
}

Ymd parseYmd(const std::string& s) {
    return {std::stoi(s.substr(0, 4)), std::stoi(s.substr(5, 2)), std::stoi(s.substr(8, 2))};
}

// Howard Hinnant's days_from_civil: proleptic Gregorian date -> days since 1970-01-01.
long daysFromCivil(Ymd v) {
    const int y = v.y - (v.m <= 2);
    const int era = (y >= 0 ? y : y - 399) / 400;
    const long yoe = y - era * 400;
    const long doy = (153 * (v.m + (v.m > 2 ? -3 : 9)) + 2) / 5 + v.d - 1;
    const long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097L + doe - 719468;
}
}  // namespace

bool isValidDate(const std::string& s) {
    if (!hasDateShape(s)) return false;
    const Ymd v = parseYmd(s);
    return v.m >= 1 && v.m <= 12 && v.d >= 1 && v.d <= daysInMonth(v.y, v.m);
}

bool isValidTime(const std::string& s) {
    if (s.size() != 5 || s[2] != ':' || !isDigits(s, 0, 2) || !isDigits(s, 3, 2)) return false;
    return std::stoi(s.substr(0, 2)) < 24 && std::stoi(s.substr(3, 2)) < 60;
}

long dayNumber(const std::string& date) {
    return daysFromCivil(parseYmd(date));
}

std::string todayIso() {
    std::time_t now = std::time(nullptr);
    char buffer[11];
    std::strftime(buffer, sizeof buffer, "%Y-%m-%d", std::localtime(&now));
    return buffer;
}