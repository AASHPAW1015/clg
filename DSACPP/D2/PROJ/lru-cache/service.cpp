// service.cpp — Module owner: Ashutosh
#include "service.h"

Service::Service(Database& db, ICache* cache) : db_(db), cache_(cache) {}

RequestResult Service::request(int key) {
    RequestResult r;
    r.key = key;
    ++stats_.requests;

    // 1. Try the cache first.
    if (cache_) {
        int value = cache_->get(key);
        if (value != -1) {
            ++stats_.hits;
            r.hit = r.found = true;
            r.value = value;
            return r;
        }
    }

    // 2. Miss (or no cache): go to the slow database.
    ++stats_.misses;
    ++stats_.dbReads;
    int value = db_.fetch(key);
    if (value == -1) return r;          // no such account: nothing to cache

    // 3. Remember it for next time.
    r.found = true;
    r.value = value;
    if (cache_) {
        r.evicted = cache_->put(key, value);
        if (r.evicted) ++stats_.evictions;
    }
    return r;
}
