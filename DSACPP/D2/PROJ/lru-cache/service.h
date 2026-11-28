// service.h — Module owner: Ashutosh
//
// The application layer: "cache-aside" (also called read-through).
//
//     request(key)
//       cache on?  -> cache.get(key)
//                      hit  -> return it          (no DB touched)
//                      miss -> fall through
//       db.fetch(key)                              (slow full scan)
//       found?     -> cache.put(key, value)        (may evict the LRU entry)
//
// Passing cache = nullptr switches to "traditional" mode: every request goes
// to the database. That is the toggle used for the comparison.
//
// Design choice: accounts that don't exist are NOT cached (no "negative
// caching"), so repeated requests for a missing account scan the DB each time.
#pragma once

#include <optional>
#include "cache_interface.h"
#include "db.h"
#include "stats.h"

struct RequestResult {
    int                key     = 0;
    int                value   = -1;
    bool               hit     = false;   // served from the cache
    bool               found   = false;   // account exists
    std::optional<int> evicted;           // key pushed out to make room
};

class Service {
public:
    Service(Database& db, ICache* cache);   // cache may be nullptr

    RequestResult request(int key);

    const Stats& stats() const { return stats_; }
    Stats&       stats()       { return stats_; }
    bool         cacheEnabled() const { return cache_ != nullptr; }

private:
    Database& db_;
    ICache*   cache_;
    Stats     stats_;
};
