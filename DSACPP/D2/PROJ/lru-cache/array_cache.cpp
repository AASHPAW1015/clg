// array_cache.cpp — Module owner: Hazel
#include "array_cache.h"

using namespace std;

ArrayCache::ArrayCache(size_t capacity) : capacity_(capacity) {
    entries_.reserve(capacity);
}

int ArrayCache::indexOf(int key) const {
    for (size_t i = 0; i < entries_.size(); ++i) {   // O(C) linear search
        if (entries_[i].first == key) return static_cast<int>(i);
    }
    return -1;
}

void ArrayCache::moveToFront(size_t index) {
    pair<int, int> entry = entries_[index];
    for (size_t i = index; i > 0; --i) {             // O(C) shift right by one
        entries_[i] = entries_[i - 1];
    }
    entries_[0] = entry;
}

int ArrayCache::get(int key) {
    int i = indexOf(key);
    if (i < 0) return -1;                                 // missing key
    moveToFront(static_cast<size_t>(i));
    return entries_[0].second;
}

optional<int> ArrayCache::put(int key, int value) {
    if (capacity_ == 0) return nullopt;              // zero capacity

    int i = indexOf(key);
    if (i >= 0) {                                         // existing key
        entries_[static_cast<size_t>(i)].second = value;
        moveToFront(static_cast<size_t>(i));
        return nullopt;
    }

    optional<int> evicted;
    if (entries_.size() == capacity_) {                   // full: drop the last one
        evicted = entries_.back().first;
        entries_.pop_back();
    }
    entries_.push_back({key, value});
    moveToFront(entries_.size() - 1);
    return evicted;
}
