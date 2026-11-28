#pragma once
#include <functional>
#include <string>
#include <vector>
#include "DayChain.hpp"

enum class InsertResult { NewDay, Retest, Duplicate, TooOld };

// Circular array of day slots. A reading's slot is dayNumber(date) % capacity,
// like a hash function keyed on the date; same-day readings chain in that
// slot's DayChain. The log holds the newest `capacity` days: a newer day that
// lands on an occupied slot evicts the older day stored there.
class ReefLog {
public:
    explicit ReefLog(size_t capacity = 365);

    InsertResult insert(const Reading& r);
    const DayChain* findDay(const std::string& date) const;
    bool update(const Reading& r);              // same date + time is replaced
    bool removeDay(const std::string& date);    // clears the day and its retests

    std::vector<Reading> latestPerDay() const;  // oldest -> newest, one per day
    std::vector<Reading> allReadings() const;   // oldest -> newest, with retests
    std::vector<Reading> latestInRange(const std::string& from, const std::string& to) const;

    size_t dayCount() const;
    size_t readingCount() const;
    size_t capacity() const { return slots_.size(); }

private:
    struct Slot;
    using Visitor = std::function<void(const DayChain&)>;

    size_t indexOf(long day) const;
    long oldestDay() const { return newest_ - static_cast<long>(capacity()) + 1; }
    bool inWindow(long day) const;
    const Slot* liveSlot(long day) const;
    Slot* liveSlot(long day);
    void advanceTo(long day);
    bool claim(Slot& slot, long day);
    void forEachDay(long from, long to, const Visitor& visit) const;

    std::vector<Slot> slots_;
    long newest_ = 0;
    bool hasData_ = false;
};

struct ReefLog::Slot {
    long day = 0;
    bool used = false;
    DayChain chain;
};