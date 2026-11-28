#include <iostream>
#include <vector>
using namespace std;

class Node {
public:
  int val;
  Node *next;
  Node *prev;
  Node *child;

  Node(int val) {
    this->val = val;
    this->next = nullptr;
    this->prev = nullptr;
  }
};

class DLL {
private:
  Node *head;
  Node *tail;

public:
  DLL() {
    head = nullptr;
    tail = nullptr;
  }

  void push_front(Node *head, int val) {
    Node *newNd = new Node(val);
    if (!head) {
    }
  }
}
