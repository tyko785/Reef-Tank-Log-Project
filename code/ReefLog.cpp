#include "ReefLog.hpp"
#include <algorithm>

ReefLog::ReefLog(size_t capacity) : slots_(std::max<size_t>(capacity, 1)) {}

InsertResult ReefLog::insert(const Reading& r) {
    const size_t i = lowerBound(r.date);
    if (holds(i, r.date)) return at(i).chain.insert(r) ? InsertResult::Retest : InsertResult::Duplicate;
    if (isFull() && i == 0) return InsertResult::TooOld;  // older than every stored day
    return addDay(i, r);
}

const DayChain* ReefLog::findDay(const std::string& date) const {
    const size_t i = lowerBound(date);
    return holds(i, date) ? &at(i).chain : nullptr;
}

bool ReefLog::update(const Reading& r) {
    const size_t i = lowerBound(r.date);
    return holds(i, r.date) && at(i).chain.replace(r);
}

bool ReefLog::removeDay(const std::string& date) {
    const size_t i = lowerBound(date);
    if (!holds(i, date)) return false;
    closeGap(i);
    return true;
}

std::vector<Reading> ReefLog::latestPerDay() const {
    std::vector<Reading> out;
    for (size_t i = 0; i < count_; ++i) out.push_back(*at(i).chain.latest());
    return out;
}

std::vector<Reading> ReefLog::allReadings() const {
    std::vector<Reading> out;
    for (size_t i = 0; i < count_; ++i)
        for (const Reading& r : at(i).chain.oldestFirst()) out.push_back(r);
    return out;
}

std::vector<Reading> ReefLog::latestInRange(const std::string& from, const std::string& to) const {
    std::vector<Reading> out;
    for (size_t i = lowerBound(from); i < count_ && at(i).date <= to; ++i)
        out.push_back(*at(i).chain.latest());
    return out;
}

size_t ReefLog::readingCount() const {
    size_t count = 0;
    for (size_t i = 0; i < count_; ++i) count += at(i).chain.size();
    return count;
}

// ---------- private helpers ----------

// Binary search: position of the first day on or after `date` (ISO dates sort as text).
size_t ReefLog::lowerBound(const std::string& date) const {
    size_t lo = 0, hi = count_;
    while (lo < hi) {
        const size_t mid = (lo + hi) / 2;
        if (at(mid).date < date) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

bool ReefLog::holds(size_t i, const std::string& date) const {
    return i < count_ && at(i).date == date;
}

// Stores a new day at position i, overwriting the oldest day if the buffer is full.
InsertResult ReefLog::addDay(size_t i, const Reading& r) {
    if (isFull()) { dropOldest(); --i; }
    openGap(i);
    at(i).date = r.date;
    at(i).chain.clear();
    at(i).chain.insert(r);
    return InsertResult::NewDay;
}

void ReefLog::dropOldest() {
    at(0).chain.clear();
    head_ = (head_ + 1) % capacity();
    --count_;
}

// Shifts days i.. one slot newer to make room at i. Appending (i == count_) moves nothing.
void ReefLog::openGap(size_t i) {
    for (size_t j = count_; j > i; --j) at(j) = std::move(at(j - 1));
    ++count_;
}

// Removes day i and shifts the newer days back one slot.
void ReefLog::closeGap(size_t i) {
    for (size_t j = i; j + 1 < count_; ++j) at(j) = std::move(at(j + 1));
    at(count_ - 1).chain.clear();
    --count_;
}