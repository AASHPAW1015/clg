// dll.h — Module owner: Ashutosh
//
// Doubly linked list that keeps the cache's RECENCY ORDER.
//
//     head_ <-> [most recent] <-> ... <-> [least recent] <-> tail_
//
// head_ and tail_ are sentinel (dummy) nodes. Because of them, every real
// node always has a real prev and a real next, so no operation needs a
// special case for "first node", "last node" or "empty list".
//
// Why DOUBLY linked: to unlink a node from the middle in O(1) we need its
// prev pointer. A singly linked list would have to walk from the head to
// find it, which is O(n).
//
// The list never allocates memory. It only links nodes it is given (they
// come from the Arena).
#pragma once

#include <cstddef>
#include "node.h"

class DoublyLinkedList {
public:
    DoublyLinkedList();

    void  pushFront(Node* node);     // O(1): insert as most recent
    void  remove(Node* node);        // O(1): unlink from anywhere
    void  moveToFront(Node* node);   // O(1): remove + pushFront
    Node* popBack();                 // O(1): unlink and return the LRU node

    Node* front() const;             // most recent, nullptr if empty
    Node* back()  const;             // least recent, nullptr if empty

    bool        empty() const { return size_ == 0; }
    std::size_t size()  const { return size_; }

    // Visit nodes from most recent to least recent.
    template <typename Fn>
    void forEach(Fn fn) const {
        for (const Node* n = head_.next; n != &tail_; n = n->next) fn(*n);
    }

    // The sentinels' addresses are stored inside the nodes,
    // so the list must never be copied or moved.
    DoublyLinkedList(const DoublyLinkedList&)            = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

private:
    Node        head_;   // sentinel before the most recent node
    Node        tail_;   // sentinel after the least recent node
    std::size_t size_ = 0;
};
