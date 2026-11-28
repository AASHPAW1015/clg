// array_cache.h — Module owner: Hazel
//
// A simple array-based LRU cache, used as the comparison baseline.
//
//     entries_[0]      = most recently used
//     entries_.back()  = least recently used
//
// It uses the SAME eviction policy as LRUCache, so both make identical
// hit/miss decisions. Only the cost of each operation differs:
//
//                    ArrayCache                    LRUCache
//     find a key     linear search, O(C)           hash map, O(1) expected
//     move to front  shift elements, O(C)          relink 4 pointers, O(1)
//     evict          pop_back, O(1)                popBack, O(1)
//     get / put      O(C)                          O(1) expected
//
// For small C the array can still be fast in practice: scanning a few dozen
// contiguous pairs is very CPU-cache friendly.
#pragma once

#include "cache_interface.h"

class ArrayCache : public ICache {
public:
    explicit ArrayCache(std::size_t capacity);

    int get(int key) override;
    std::optional<int> put(int key, int value) override;
    std::vector<std::pair<int, int>> order() const override { return entries_; }

    std::size_t size()     const override { return entries_.size(); }
    std::size_t capacity() const override { return capacity_; }
    std::string name()     const override { return "Array (linear search)"; }

private:
    int  indexOf(int key) const;        // position of key, or -1
    void moveToFront(std::size_t index);

    std::size_t                      capacity_;
    std::vector<std::pair<int, int>> entries_;   // (key, value)
};
