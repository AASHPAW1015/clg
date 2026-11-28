// lru_cache.cpp — Module owner: Ashutosh
#include "lru_cache.h"

using namespace std;

LRUCache::LRUCache(size_t capacity) : capacity_(capacity), arena_(capacity) {
    map_.reserve(capacity);   // avoid rehashing while the cache fills up
}

int LRUCache::get(int key) {
    auto it = map_.find(key);                  // O(1) expected
    if (it == map_.end()) return -1;           // missing key

    Node* node = it->second;
    list_.moveToFront(node);                   // now the most recently used
    return node->value;
}

optional<int> LRUCache::put(int key, int value) {
    if (capacity_ == 0) return nullopt;   // zero capacity: store nothing

    auto it = map_.find(key);
    if (it != map_.end()) {                    // existing key: update + refresh
        it->second->value = value;
        list_.moveToFront(it->second);
        return nullopt;
    }

    optional<int> evicted;
    if (map_.size() == capacity_) {            // full: evict least recently used
        Node* lru = list_.popBack();
        map_.erase(lru->key);                  // this is why the node stores its key
        evicted = lru->key;
        arena_.release(lru);                   // slot goes back to the free list
    }

    Node* node = arena_.acquire();             // never null here: a slot is free
    node->key   = key;
    node->value = value;
    list_.pushFront(node);
    map_.emplace(key, node);
    return evicted;
}

vector<pair<int, int>> LRUCache::order() const {
    vector<pair<int, int>> out;
    out.reserve(list_.size());
    list_.forEach([&](const Node& n) { out.emplace_back(n.key, n.value); });
    return out;
}

int LRUCache::slotOf(int key) const {
    auto it = map_.find(key);
    return it == map_.end() ? -1 : arena_.slotIndex(it->second);
}
