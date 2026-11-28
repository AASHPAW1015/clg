// node.h — Module owner: Ashutosh
//
// One entry in the cache. A plain struct on purpose: the DoublyLinkedList
// owns and rearranges nodes, so a node needs no behaviour of its own.
#pragma once

struct Node {
    int   key   = 0;        // stored so eviction knows which map entry to erase
    int   value = 0;
    Node* prev  = nullptr;
    Node* next  = nullptr;
};
