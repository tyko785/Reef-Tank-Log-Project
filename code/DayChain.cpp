#include "DayChain.hpp"
#include <algorithm>

bool DayChain::insert(const Reading& r) {
    std::unique_ptr<Node>* link = &head_;
    while (*link && (*link)->reading.time > r.time) link = &(*link)->next;
    if (*link && (*link)->reading.time == r.time) return false;
    *link = std::make_unique<Node>(Node{r, std::move(*link)});
    ++size_;
    return true;
}

bool DayChain::replace(const Reading& r) {
    Node* node = findTime(r.time);
    if (!node) return false;
    node->reading = r;
    return true;
}

const Reading* DayChain::latest() const {
    return head_ ? &head_->reading : nullptr;
}

std::vector<Reading> DayChain::oldestFirst() const {
    std::vector<Reading> out;
    for (Node* n = head_.get(); n; n = n->next.get()) out.push_back(n->reading);
    std::reverse(out.begin(), out.end());
    return out;
}

void DayChain::clear() {
    head_.reset();
    size_ = 0;
}

DayChain::Node* DayChain::findTime(const std::string& time) const {
    for (Node* n = head_.get(); n; n = n->next.get())
        if (n->reading.time == time) return n;
    return nullptr;
}