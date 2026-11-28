#include <algorithm>
#include <iostream>
#include <queue>
#include <vector>
using namespace std;

class BPlusTree {
private:
  static const int ORDER = 4;
  static const int MAX_KEYS = ORDER - 1;

  struct Node {
    bool leaf;
    vector<int> keys;
    vector<Node *> children;
    Node *next;

    Node(bool isLeaf = false) {
      leaf = isLeaf;
      next = nullptr;
    }
  };

  Node *root;
  int nodeAccesses;

  // Returns the index of the child to follow
  int findChildIndex(Node *node, int key) {
    return upper_bound(node->keys.begin(), node->keys.end(), key) -
           node->keys.begin();
  }

  // Search recursively and return the right-side split information.
  Node *insertRecursive(Node *node, int key, int &promotedKey) {
    if (node->leaf) {
      auto it = lower_bound(node->keys.begin(), node->keys.end(), key);

      if (it != node->keys.end() && *it == key)
        return nullptr; // Duplicate key

      node->keys.insert(it, key);

      if ((int)node->keys.size() <= MAX_KEYS)
        return nullptr;

      // Split leaf
      Node *newLeaf = new Node(true);

      int splitIndex = node->keys.size() / 2;

      newLeaf->keys.assign(node->keys.begin() + splitIndex, node->keys.end());

      node->keys.erase(node->keys.begin() + splitIndex, node->keys.end());

      newLeaf->next = node->next;
      node->next = newLeaf;

      promotedKey = newLeaf->keys.front();
      return newLeaf;
    }

    int index = findChildIndex(node, key);

    Node *newChild = insertRecursive(node->children[index], key, promotedKey);

    if (!newChild)
      return nullptr;

    // Insert separator and new child
    node->keys.insert(node->keys.begin() + index, promotedKey);

    node->children.insert(node->children.begin() + index + 1, newChild);

    if ((int)node->keys.size() <= MAX_KEYS)
      return nullptr;

    // Split internal node
    Node *newInternal = new Node(false);

    int mid = node->keys.size() / 2;

    promotedKey = node->keys[mid];

    newInternal->keys.assign(node->keys.begin() + mid + 1, node->keys.end());

    newInternal->children.assign(node->children.begin() + mid + 1,
                                 node->children.end());

    node->keys.erase(node->keys.begin() + mid, node->keys.end());

    node->children.erase(node->children.begin() + mid + 1,
                         node->children.end());

    return newInternal;
  }

  void insertKey(int key) {
    if (!root) {
      root = new Node(true);
      root->keys.push_back(key);
      return;
    }

    int promotedKey = 0;

    Node *newNode = insertRecursive(root, key, promotedKey);

    if (newNode) {
      Node *newRoot = new Node(false);

      newRoot->keys.push_back(promotedKey);
      newRoot->children.push_back(root);
      newRoot->children.push_back(newNode);

      root = newRoot;
    }
  }

  bool searchKey(int key) {
    nodeAccesses = 0;
    Node *current = root;

    while (current) {
      nodeAccesses++;

      if (current->leaf) {
        return binary_search(current->keys.begin(), current->keys.end(), key);
      }

      int index = findChildIndex(current, key);
      current = current->children[index];
    }

    return false;
  }

  void rangeSearch(int low, int high) {
    nodeAccesses = 0;

    Node *current = root;

    // Find the leaf containing the lower bound
    while (current && !current->leaf) {
      nodeAccesses++;
      current = current->children[findChildIndex(current, low)];
    }

    if (!current)
      return;

    nodeAccesses++;

    while (current) {
      for (int key : current->keys) {
        if (key >= low && key <= high)
          cout << key << " ";

        if (key > high)
          return;
      }

      current = current->next;

      if (current)
        nodeAccesses++;
    }
  }

  void printLevels() {
    if (!root) {
      cout << "Tree is empty.\n";
      return;
    }

    queue<Node *> q;
    q.push(root);

    while (!q.empty()) {
      int count = q.size();

      while (count--) {
        Node *node = q.front();
        q.pop();

        cout << "[";

        for (int i = 0; i < (int)node->keys.size(); i++) {
          cout << node->keys[i];

          if (i != (int)node->keys.size() - 1)
            cout << " | ";
        }

        cout << "] ";

        if (!node->leaf) {
          for (Node *child : node->children)
            q.push(child);
        }
      }

      cout << "\n";
    }
  }

  void printLeaves() {
    if (!root) {
      cout << "Tree is empty.\n";
      return;
    }

    Node *current = root;

    while (!current->leaf)
      current = current->children[0];

    cout << "Leaf nodes: ";

    while (current) {
      cout << "[";

      for (int i = 0; i < (int)current->keys.size(); i++) {
        cout << current->keys[i];

        if (i != (int)current->keys.size() - 1)
          cout << " ";
      }

      cout << "] -> ";
      current = current->next;
    }

    cout << "NULL\n";
  }

  void collectKeys(Node *node, vector<int> &result) {
    if (!node)
      return;

    if (node->leaf) {
      for (int key : node->keys)
        result.push_back(key);
      return;
    }

    for (Node *child : node->children)
      collectKeys(child, result);
  }

  void destroy(Node *node) {
    if (!node)
      return;

    for (Node *child : node->children)
      destroy(child);

    delete node;
  }

public:
  BPlusTree() {
    root = nullptr;
    nodeAccesses = 0;
  }

  ~BPlusTree() { destroy(root); }

  void insert(int key) { insertKey(key); }

  void search(int key) {
    bool found = searchKey(key);

    cout << (found ? "Key found.\n" : "Key not found.\n");
    cout << "Nodes accessed: " << nodeAccesses << "\n";
  }

  void rangeQuery(int low, int high) {
    if (low > high) {
      cout << "Invalid range.\n";
      return;
    }

    cout << "Keys in range [" << low << ", " << high << "]: ";

    rangeSearch(low, high);

    cout << "\nLeaf nodes accessed: " << nodeAccesses << "\n";
  }

  void displayTree() {
    cout << "B+ Tree (Level Order):\n";
    printLevels();
  }

  void displayLeaves() { printLeaves(); }

  void displayAll() {
    vector<int> result;
    collectKeys(root, result);

    cout << "All keys: ";

    for (int key : result)
      cout << key << " ";

    cout << "\n";
  }

  void deleteKey(int key) {
    vector<int> result;
    collectKeys(root, result);

    auto it = find(result.begin(), result.end(), key);

    if (it == result.end()) {
      cout << "Key not found.\n";
      return;
    }

    result.erase(it);

    // Rebuild tree from remaining keys
    destroy(root);
    root = nullptr;

    for (int value : result)
      insertKey(value);

    cout << "Key deleted successfully.\n";
  }
};

int main() {
  BPlusTree tree;
  int choice, value, low, high;

  do {
    cout << "\n===== B+ TREE MENU =====\n";
    cout << "1. Insert\n";
    cout << "2. Search\n";
    cout << "3. Delete\n";
    cout << "4. Display Tree Level-wise\n";
    cout << "5. Display Linked Leaf Nodes\n";
    cout << "6. Display All Sorted Keys\n";
    cout << "7. Range Search\n";
    cout << "0. Exit\n";
    cout << "Enter choice: ";
    cin >> choice;

    switch (choice) {
    case 1:
      cout << "Enter key: ";
      cin >> value;
      tree.insert(value);
      break;

    case 2:
      cout << "Enter key to search: ";
      cin >> value;
      tree.search(value);
      break;

    case 3:
      cout << "Enter key to delete: ";
      cin >> value;
      tree.deleteKey(value);
      break;

    case 4:
      tree.displayTree();
      break;

    case 5:
      tree.displayLeaves();
      break;

    case 6:
      tree.displayAll();
      break;

    case 7:
      cout << "Enter lower and upper limits: ";
      cin >> low >> high;
      tree.rangeQuery(low, high);
      break;

    case 0:
      cout << "Exiting...\n";
      break;

    default:
      cout << "Invalid choice!\n";
    }

  } while (choice != 0);

  return 0;
}
