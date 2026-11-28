// cache_interface.h — Module owner: Ashutosh
//
// Common interface for every cache in the project, so the service, the tests
// and the benchmarks can swap the LRU cache and the array cache freely.
//
// Convention from the problem statement: get() returns -1 for a missing key.
// That means -1 itself can never be stored as a value.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class ICache {
public:
    virtual ~ICache() = default;

    virtual int get(int key) = 0;                        // -1 if missing
    virtual std::optional<int> put(int key, int value) = 0;  // evicted key, if any

    // (key, value) pairs from most- to least-recently used.
    virtual std::vector<std::pair<int, int>> order() const = 0;

    virtual std::size_t size()     const = 0;
    virtual std::size_t capacity() const = 0;
    virtual std::string name()     const = 0;
};
