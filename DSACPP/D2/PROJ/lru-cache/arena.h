// arena.h — Module owner: Ashutosh
//
// The arena is the memory the cache's nodes live in.
//
// All C nodes are allocated ONCE, up front, in one contiguous block. After
// that, no Node is ever new'd or deleted: free slots are handed out and taken
// back through a free list (used as a stack). The vector is never resized,
// so pointers into it stay valid for the arena's whole life.
//
// Result: the cache uses exactly O(C) memory, fixed at startup, and a put()
// never calls the memory allocator for a node.
#pragma once

#include <cstddef>
#include <vector>
#include "node.h"

class Arena {
public:
    explicit Arena(std::size_t capacity);

    Node* acquire();             // a free slot, or nullptr if all are in use
    void  release(Node* node);   // give a slot back to the free list

    std::size_t capacity() const { return slots_.size(); }
    std::size_t inUse()    const { return slots_.size() - freeList_.size(); }

    int         slotIndex(const Node* node) const;   // 0..C-1 (for display)
    const void* base() const { return slots_.data(); }

    Arena(const Arena&)            = delete;   // nodes point into slots_,
    Arena& operator=(const Arena&) = delete;   // so the arena must not be copied

private:
    std::vector<Node>  slots_;      // the C nodes, contiguous
    std::vector<Node*> freeList_;   // slots not currently holding an entry
};
