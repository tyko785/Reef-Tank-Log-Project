#pragma once
#include <memory>
#include <vector>
#include "Reading.hpp"

// Singly linked list of one day's readings, kept sorted newest-first by time.
// The 08:00 scheduled test plus any retests after dosing, the same way a hash
// table chains values that land in the same bucket.
class DayChain {
public:
    // Adds a reading in time order. Returns false if that time already exists.
    bool insert(const Reading& r);

    // Replaces the reading with the same time. Returns false if there is none.
    bool replace(const Reading& r);

    // Most recent reading of the day, or nullptr if empty.
    const Reading* latest() const;

    std::vector<Reading> oldestFirst() const;
    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    void clear();

private:
    struct Node {
        Reading reading;
        std::unique_ptr<Node> next;
    };
    Node* findTime(const std::string& time) const;

    std::unique_ptr<Node> head_;
    size_t size_ = 0;
};