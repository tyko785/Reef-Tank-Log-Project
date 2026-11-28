#include "ReefLog.hpp"
#include <algorithm>
#include "DateUtil.hpp"

ReefLog::ReefLog(size_t capacity) : slots_(std::max<size_t>(capacity, 1)) {}

InsertResult ReefLog::insert(const Reading& r) {
    const long day = dayNumber(r.date);
    if (hasData_ && day < oldestDay()) return InsertResult::TooOld;
    advanceTo(day);
    Slot& slot = slots_[indexOf(day)];
    const bool isNewDay = claim(slot, day);
    if (!slot.chain.insert(r)) return InsertResult::Duplicate;
    return isNewDay ? InsertResult::NewDay : InsertResult::Retest;
}

const DayChain* ReefLog::findDay(const std::string& date) const {
    const Slot* slot = liveSlot(dayNumber(date));
    return slot ? &slot->chain : nullptr;
}

bool ReefLog::update(const Reading& r) {
    Slot* slot = liveSlot(dayNumber(r.date));
    return slot && slot->chain.replace(r);
}

bool ReefLog::removeDay(const std::string& date) {
    Slot* slot = liveSlot(dayNumber(date));
    if (!slot) return false;
    slot->chain.clear();
    return true;
}

std::vector<Reading> ReefLog::latestPerDay() const {
    std::vector<Reading> out;
    forEachDay(oldestDay(), newest_, [&](const DayChain& c) { out.push_back(*c.latest()); });
    return out;
}

std::vector<Reading> ReefLog::allReadings() const {
    std::vector<Reading> out;
    forEachDay(oldestDay(), newest_, [&](const DayChain& c) {
        for (const Reading& r : c.oldestFirst()) out.push_back(r);
    });
    return out;
}

std::vector<Reading> ReefLog::latestInRange(const std::string& from, const std::string& to) const {
    std::vector<Reading> out;
    forEachDay(dayNumber(from), dayNumber(to), [&](const DayChain& c) { out.push_back(*c.latest()); });
    return out;
}

size_t ReefLog::dayCount() const {
    size_t count = 0;
    forEachDay(oldestDay(), newest_, [&](const DayChain&) { ++count; });
    return count;
}

size_t ReefLog::readingCount() const {
    size_t count = 0;
    forEachDay(oldestDay(), newest_, [&](const DayChain& c) { count += c.size(); });
    return count;
}

// ---------- private helpers ----------

size_t ReefLog::indexOf(long day) const {
    const long cap = static_cast<long>(capacity());
    return static_cast<size_t>(((day % cap) + cap) % cap);  // safe for negative days
}

bool ReefLog::inWindow(long day) const {
    return hasData_ && day >= oldestDay() && day <= newest_;
}

const ReefLog::Slot* ReefLog::liveSlot(long day) const {
    if (!inWindow(day)) return nullptr;
    const Slot& slot = slots_[indexOf(day)];
    return (slot.used && slot.day == day && !slot.chain.empty()) ? &slot : nullptr;
}

ReefLog::Slot* ReefLog::liveSlot(long day) {
    return const_cast<Slot*>(static_cast<const ReefLog*>(this)->liveSlot(day));
}

void ReefLog::advanceTo(long day) {
    if (hasData_ && day <= newest_) return;
    newest_ = day;
    hasData_ = true;
}

// Points the slot at `day`, evicting whatever older day it held. True if the day is new.
bool ReefLog::claim(Slot& slot, long day) {
    if (!slot.used || slot.day != day) slot.chain.clear();
    slot.used = true;
    slot.day = day;
    return slot.chain.empty();
}

void ReefLog::forEachDay(long from, long to, const Visitor& visit) const {
    if (!hasData_) return;
    for (long d = std::max(from, oldestDay()); d <= std::min(to, newest_); ++d)
        if (const Slot* slot = liveSlot(d)) visit(slot->chain);
}