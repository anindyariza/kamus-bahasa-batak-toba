#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <vector>

enum Color { RED, BLACK };

struct Node {
    std::string key;
    std::string value;
    Color color;
    Node *parent, *left, *right;

    // Constructor
    Node(std::string key, std::string value) : key(key), value(value), color(RED),
                                                parent(nullptr), left(nullptr), right(nullptr) {}
};

class RedBlackTree {
private:
    Node *root;
    Node *nil; // Sentinel node

    void rotateLeft(Node *x) {
        Node *y = x->right;
        x->right = y->left;
        if (y->left != nil) {
            y->left->parent = x;
        }
        y->parent = x->parent;
        if (x->parent == nullptr) {
            root = y;
        } else if (x == x->parent->left) {
            x->parent->left = y;
        } else {
            x->parent->right = y;
        }
        y->left = x;
        x->parent = y;
    }

    void rotateRight(Node *y) {
        Node *x = y->left;
        y->left = x->right;
        if (x->right != nil) {
            x->right->parent = y;
        }
        x->parent = y->parent;
        if (y->parent == nullptr) {
            root = x;
        } else if (y == y->parent->left) {
            y->parent->left = x;
        } else {
            y->parent->right = x;
        }
        x->right = y;
        y->parent = x;
    }

    void fixInsert(Node *k) {
        Node *u;
        while (k->parent->color == RED) {
            if (k->parent == k->parent->parent->left) {
                u = k->parent->parent->right;
                if (u->color == RED) {
                    u->color = BLACK;
                    k->parent->color = BLACK;
                    k->parent->parent->color = RED;
                    k = k->parent->parent;
                } else {
                    if (k == k->parent->right) {
                        k = k->parent;
                        rotateLeft(k);
                    }
                    k->parent->color = BLACK;
                    k->parent->parent->color = RED;
                    rotateRight(k->parent->parent);
                }
            } else {
                u = k->parent->parent->left;
                if (u->color == RED) {
                    u->color = BLACK;
                    k->parent->color = BLACK;
                    k->parent->parent->color = RED;
                    k = k->parent->parent;
                } else {
                    if (k == k->parent->left) {
                        k = k->parent;
                        rotateRight(k);
                    }
                    k->parent->color = BLACK;
                    k->parent->parent->color = RED;
                    rotateLeft(k->parent->parent);
                }
            }
            if (k == root) {
                break;
            }
        }
        root->color = BLACK;
    }

    void inorderHelper(Node *node) {
        if (node != nil) {
            inorderHelper(node->left);
            std::cout << node->key << ": " << node->value << std::endl;
            inorderHelper(node->right);
        }
    }

public:
    RedBlackTree() {
        nil = new Node("", "");
        nil->color = BLACK;
        root = nil;
    }

    void insert(std::string key, std::string value) {
        Node *node = new Node(key, value);
        node->parent = nullptr;
        node->left = nil;
        node->right = nil;
        node->color = RED;

        Node *y = nullptr;
        Node *x = this->root;

        while (x != nil) {
            y = x;
            if (node->key < x->key) {
                x = x->left;
            } else {
                x = x->right;
            }
        }

        node->parent = y;
        if (y == nullptr) {
            root = node;
        } else if (node->key < y->key) {
            y->left = node;
        } else {
            y->right = node;
        }

        if (node->parent == nullptr) {
            node->color = BLACK;
            return;
        }

        if (node->parent->parent == nullptr) {
            return;
        }

        fixInsert(node);
    }

    Node* search(std::string key) {
        Node *temp = root;
        while (temp != nil && key != temp->key) {
            if (key < temp->key) {
                temp = temp->left;
            } else {
                temp = temp->right;
            }
        }
        return temp;
    }

    bool isNil(Node* node) {
        return node == nil;
    }

    void inorder() {
        inorderHelper(this->root);
    }
};

// Function to parse the markdown file and build the RBT
void buildRBTFromFile(const std::string& filename, RedBlackTree& rbt) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return;
    }

    std::string line;
    std::string currentKey;
    std::stringstream ss;

    while (std::getline(file, line)) {
        if (line.rfind("### ", 0) == 0) { // New key (e.g., "### Key")
            if (!currentKey.empty() && ss.tellp() > 0) {
                rbt.insert(currentKey, ss.str());
                ss.str(""); // Clear stringstream
                ss.clear(); // Clear any error flags
            }
            currentKey = line.substr(4); // Extract key
        } else if (!currentKey.empty()) { // Append to value
            ss << line << "\n";
        }
    }

    // Insert the last entry
    if (!currentKey.empty() && ss.tellp() > 0) {
        rbt.insert(currentKey, ss.str());
    }

    file.close();
}

int main() {
    RedBlackTree rbt;
    buildRBTFromFile("kamus-bahasa-indonesia-batak-toba.md", rbt);

    std::cout << "RBT built. Enter 'q' to quit." << std::endl;
    std::string searchTerm;
    while (true) {
        std::cout << "Search term: ";
        std::getline(std::cin, searchTerm);
        if (searchTerm == "q") {
            break;
        }

        Node* result = rbt.search(searchTerm);
        if (!rbt.isNil(result)) {
            std::cout << "Found: " << result->key << "\n" << result->value << std::endl;
        } else {
            std::cout << "Not found." << std::endl;
        }
    }

    return 0;
}
