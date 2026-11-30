#pragma once
#include <string>
#include <vector>
#include "DayChain.hpp"

enum class InsertResult { NewDay, Retest, Duplicate, TooOld };

// Ring buffer holding the last `capacity` test days, oldest to newest.
// Each slot is one day: its date plus a DayChain of that day's readings
// (the scheduled test and any retests). When all slots are full, a new day
// overwrites the oldest day. Days stay in date order, so lookups use binary search.
class ReefLog {
public:
    explicit ReefLog(size_t capacity = 31);

    InsertResult insert(const Reading& r);
    const DayChain* findDay(const std::string& date) const;
    bool update(const Reading& r);              // same date + time is replaced
    bool removeDay(const std::string& date);    // clears the day and its retests

    std::vector<Reading> latestPerDay() const;  // oldest -> newest, one per day
    std::vector<Reading> allReadings() const;   // oldest -> newest, with retests
    std::vector<Reading> latestInRange(const std::string& from, const std::string& to) const;

    size_t dayCount() const { return count_; }
    size_t readingCount() const;
    size_t capacity() const { return slots_.size(); }

private:
    struct Slot {
        std::string date;
        DayChain chain;
    };

    Slot& at(size_t i) { return slots_[(head_ + i) % capacity()]; }
    const Slot& at(size_t i) const { return slots_[(head_ + i) % capacity()]; }
    bool isFull() const { return count_ == capacity(); }
    size_t lowerBound(const std::string& date) const;
    bool holds(size_t i, const std::string& date) const;
    InsertResult addDay(size_t i, const Reading& r);
    void dropOldest();
    void openGap(size_t i);
    void closeGap(size_t i);

    std::vector<Slot> slots_;
    size_t head_ = 0;   // physical index of the oldest day
    size_t count_ = 0;  // number of days stored
};