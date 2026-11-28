#include <algorithm>
#include <iostream>
using namespace std;

struct Node {
  int key;
  int height;
  Node *left;
  Node *right;

  Node(int value) {
    key = value;
    height = 1;
    left = right = nullptr;
  }
};

class AVLTree {
private:
  Node *root;

  int height(Node *node) { return node ? node->height : 0; }

  int balanceFactor(Node *node) {
    if (!node)
      return 0;
    return height(node->left) - height(node->right);
  }

  void updateHeight(Node *node) {
    node->height = 1 + max(height(node->left), height(node->right));
  }

  Node *rightRotate(Node *y) {
    Node *x = y->left;
    Node *T2 = x->right;

    x->right = y;
    y->left = T2;

    updateHeight(y);
    updateHeight(x);

    cout << "Right Rotation performed\n";
    return x;
  }

  Node *leftRotate(Node *x) {
    Node *y = x->right;
    Node *T2 = y->left;

    y->left = x;
    x->right = T2;

    updateHeight(x);
    updateHeight(y);

    cout << "Left Rotation performed\n";
    return y;
  }

  Node *insert(Node *node, int key) {
    if (!node)
      return new Node(key);

    if (key < node->key)
      node->left = insert(node->left, key);
    else if (key > node->key)
      node->right = insert(node->right, key);
    else {
      cout << "Duplicate key not allowed!\n";
      return node;
    }

    updateHeight(node);
    int bf = balanceFactor(node);

    // LL Case
    if (bf > 1 && key < node->left->key)
      return rightRotate(node);

    // RR Case
    if (bf < -1 && key > node->right->key)
      return leftRotate(node);

    // LR Case
    if (bf > 1 && key > node->left->key) {
      node->left = leftRotate(node->left);
      return rightRotate(node);
    }

    // RL Case
    if (bf < -1 && key < node->right->key) {
      node->right = rightRotate(node->right);
      return leftRotate(node);
    }

    return node;
  }

  Node *minNode(Node *node) {
    while (node && node->left)
      node = node->left;
    return node;
  }

  Node *deleteNode(Node *node, int key) {
    if (!node)
      return nullptr;

    if (key < node->key)
      node->left = deleteNode(node->left, key);
    else if (key > node->key)
      node->right = deleteNode(node->right, key);
    else {
      // Node with 0 or 1 child
      if (!node->left || !node->right) {
        Node *child = node->left ? node->left : node->right;

        if (!child) {
          delete node;
          return nullptr;
        }

        Node *temp = node;
        node = child;
        delete temp;
      } else {
        // Node with 2 children
        Node *successor = minNode(node->right);
        node->key = successor->key;
        node->right = deleteNode(node->right, successor->key);
      }
    }

    if (!node)
      return nullptr;

    updateHeight(node);
    int bf = balanceFactor(node);

    // LL
    if (bf > 1 && balanceFactor(node->left) >= 0)
      return rightRotate(node);

    // LR
    if (bf > 1 && balanceFactor(node->left) < 0) {
      node->left = leftRotate(node->left);
      return rightRotate(node);
    }

    // RR
    if (bf < -1 && balanceFactor(node->right) <= 0)
      return leftRotate(node);

    // RL
    if (bf < -1 && balanceFactor(node->right) > 0) {
      node->right = rightRotate(node->right);
      return leftRotate(node);
    }

    return node;
  }

  bool search(Node *node, int key) {
    if (!node)
      return false;
    if (node->key == key)
      return true;
    if (key < node->key)
      return search(node->left, key);
    return search(node->right, key);
  }

  void inorder(Node *node) {
    if (!node)
      return;
    inorder(node->left);
    cout << node->key << " ";
    inorder(node->right);
  }

  void rangeSearch(Node *node, int low, int high) {
    if (!node)
      return;

    if (node->key > low)
      rangeSearch(node->left, low, high);

    if (node->key >= low && node->key <= high)
      cout << node->key << " ";

    if (node->key < high)
      rangeSearch(node->right, low, high);
  }

  void displayStructure(Node *node, int level) {
    if (!node)
      return;

    displayStructure(node->right, level + 1);

    for (int i = 0; i < level; i++)
      cout << "    ";

    cout << node->key << " (h=" << node->height
         << ", BF=" << balanceFactor(node) << ")\n";

    displayStructure(node->left, level + 1);
  }

  void destroy(Node *node) {
    if (!node)
      return;
    destroy(node->left);
    destroy(node->right);
    delete node;
  }

public:
  AVLTree() { root = nullptr; }

  ~AVLTree() { destroy(root); }

  void insertKey(int key) { root = insert(root, key); }

  void deleteKey(int key) {
    if (!search(root, key)) {
      cout << "Key not found!\n";
      return;
    }
    root = deleteNode(root, key);
    cout << "Deleted successfully.\n";
  }

  void searchKey(int key) {
    cout << (search(root, key) ? "Key found!\n" : "Key not found!\n");
  }

  void displayInorder() {
    cout << "Inorder: ";
    inorder(root);
    cout << "\n";
  }

  void displayTree() {
    if (!root) {
      cout << "Tree is empty.\n";
      return;
    }
    cout << "\nTree Structure (right side shown above):\n";
    displayStructure(root, 0);
  }

  void rangeQuery(int low, int high) {
    cout << "Keys in range [" << low << ", " << high << "]: ";
    rangeSearch(root, low, high);
    cout << "\n";
  }

  void minMax() {
    if (!root) {
      cout << "Tree is empty.\n";
      return;
    }

    Node *mn = minNode(root);
    Node *mx = root;

    while (mx->right)
      mx = mx->right;

    cout << "Minimum = " << mn->key << "\n";
    cout << "Maximum = " << mx->key << "\n";
  }

  void displayHeight() { cout << "Tree height = " << height(root) << "\n"; }
};

int main() {
  AVLTree tree;
  int choice, value, low, high;

  do {
    cout << "\n===== AVL TREE MENU =====\n";
    cout << "1. Insert\n";
    cout << "2. Search\n";
    cout << "3. Delete\n";
    cout << "4. Inorder Traversal\n";
    cout << "5. Range Search\n";
    cout << "6. Minimum and Maximum\n";
    cout << "7. Display Tree\n";
    cout << "8. Height\n";
    cout << "0. Exit\n";
    cout << "Enter choice: ";
    cin >> choice;

    switch (choice) {
    case 1:
      cout << "Enter value: ";
      cin >> value;
      tree.insertKey(value);
      break;

    case 2:
      cout << "Enter value to search: ";
      cin >> value;
      tree.searchKey(value);
      break;

    case 3:
      cout << "Enter value to delete: ";
      cin >> value;
      tree.deleteKey(value);
      break;

    case 4:
      tree.displayInorder();
      break;

    case 5:
      cout << "Enter lower and upper limits: ";
      cin >> low >> high;
      tree.rangeQuery(low, high);
      break;

    case 6:
      tree.minMax();
      break;

    case 7:
      tree.displayTree();
      break;

    case 8:
      tree.displayHeight();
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
