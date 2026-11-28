// dll.cpp — Module owner: Ashutosh
#include "dll.h"

DoublyLinkedList::DoublyLinkedList() {
    head_.next = &tail_;
    tail_.prev = &head_;
}

void DoublyLinkedList::pushFront(Node* node) {
    node->prev = &head_;
    node->next = head_.next;
    head_.next->prev = node;
    head_.next = node;
    ++size_;
}

void DoublyLinkedList::remove(Node* node) {
    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->prev = node->next = nullptr;
    --size_;
}

void DoublyLinkedList::moveToFront(Node* node) {
    if (head_.next == node) return;   // already the most recent
    remove(node);
    pushFront(node);
}

Node* DoublyLinkedList::popBack() {
    if (empty()) return nullptr;
    Node* lru = tail_.prev;
    remove(lru);
    return lru;
}

Node* DoublyLinkedList::front() const { return empty() ? nullptr : head_.next; }
Node* DoublyLinkedList::back()  const { return empty() ? nullptr : tail_.prev; }
