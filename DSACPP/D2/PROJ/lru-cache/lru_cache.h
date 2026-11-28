// lru_cache.h — Module owner: Ashutosh
//
// The LRU cache from the problem statement:
//     hash map  +  doubly linked list   (nodes stored in an arena)
//
//   map_   : key -> pointer to that key's node.  Finds any key in O(1).
//   list_  : the nodes in recency order.         Knows who is oldest in O(1).
//   arena_ : the C node slots, allocated once.   Fixed O(C) memory.
//
// Neither structure alone is enough: the map has no order, and the list
// can't find a key without walking it. Together, get and put are O(1).
//
// This class is PURE: on a miss, get() returns -1 and nothing else happens.
// Going to the database on a miss is the Service's job (service.h).
#pragma once

#include <unordered_map>
#include "arena.h"
#include "cache_interface.h"
#include "dll.h"

class LRUCache : public ICache {
public:
    explicit LRUCache(std::size_t capacity);

    int get(int key) override;
    std::optional<int> put(int key, int value) override;
    std::vector<std::pair<int, int>> order() const override;

    std::size_t size()     const override { return map_.size(); }
    std::size_t capacity() const override { return capacity_; }
    std::string name()     const override { return "LRU (hash map + DLL)"; }

    // Extras for the demo / tests.
    bool        contains(int key) const { return map_.count(key) != 0; }
    int         slotOf(int key) const;                 // arena slot, -1 if absent
    const void* arenaBase() const { return arena_.base(); }

private:
    std::size_t                     capacity_;
    Arena                           arena_;
    DoublyLinkedList                list_;
    std::unordered_map<int, Node*>  map_;
};
