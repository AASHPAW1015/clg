// arena.cpp — Module owner: Ashutosh
#include "arena.h"

using namespace std;

Arena::Arena(size_t capacity) : slots_(capacity) {
    freeList_.reserve(capacity);
    // Push in reverse so slot 0 is handed out first (reads nicer in the demo).
    for (size_t i = capacity; i > 0; --i) {
        freeList_.push_back(&slots_[i - 1]);
    }
}

Node* Arena::acquire() {
    if (freeList_.empty()) return nullptr;
    Node* node = freeList_.back();
    freeList_.pop_back();
    node->prev = node->next = nullptr;
    return node;
}

void Arena::release(Node* node) {
    node->prev = node->next = nullptr;
    freeList_.push_back(node);
}

int Arena::slotIndex(const Node* node) const {
    if (node == nullptr) return -1;
    return static_cast<int>(node - slots_.data());
}
