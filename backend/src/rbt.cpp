#include "../include/rbt.hpp"
#include <functional>
#include <iostream>
#include <utility>

RedBlackTree::RedBlackTree() : root(nullptr), nil(nullptr), size_(0) {
    nil = new Node("", "", "");
    nil->color = BLACK;
    nil->left = nil->right = nil->parent = nil;
    root = nil;
}

RedBlackTree::~RedBlackTree() {
    clear();
    delete nil;
}

void RedBlackTree::destroy(Node *node) {
    if (node == nil) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void RedBlackTree::clear() {
    destroy(root);
    root = nil;
    nil->parent = nil;
    size_ = 0;
}

std::size_t RedBlackTree::size() const {
    return size_;
}

bool RedBlackTree::validate() const {
    if (!nil || nil->color != BLACK || nil->left != nil || nil->right != nil) return false;
    if (root == nil) return size_ == 0;
    if (root->parent != nil || root->color != BLACK) return false;

    std::size_t count = 0;
    std::function<bool(const Node*, const Node*, const std::string*, const std::string*, int, int&)> check;
    check = [&](const Node* node, const Node* parent, const std::string* lower,
                const std::string* upper, int blackCount, int& expectedBlackCount) {
        if (node == nil) {
            ++blackCount; // nil is black
            if (expectedBlackCount == -1) expectedBlackCount = blackCount;
            return blackCount == expectedBlackCount;
        }
        if (!node || node->parent != parent) return false;
        ++count;
        if ((lower && node->key <= *lower) || (upper && node->key >= *upper)) return false;
        if (node->color != RED && node->color != BLACK) return false;
        if (node->color == RED && (node->left->color == RED || node->right->color == RED)) return false;
        if (node->color == BLACK) ++blackCount;
        return check(node->left, node, lower, &node->key, blackCount, expectedBlackCount) &&
               check(node->right, node, &node->key, upper, blackCount, expectedBlackCount);
    };
    int expectedBlackCount = -1;
    return check(root, nil, nullptr, nullptr, 0, expectedBlackCount) && count == size_;
}

Node* RedBlackTree::cloneSubtree(Node *node, Node *parent, const RedBlackTree& source) {
    if (node == source.nil) return nil;
    Node *copy = new Node(node->key, node->translation, node->part_of_speech);
    copy->examples = node->examples;
    copy->gimmick = node->gimmick;
    copy->payloads = node->payloads;
    copy->color = node->color;
    copy->parent = parent;
    copy->left = copy->right = nil;
    try {
        copy->left = cloneSubtree(node->left, copy, source);
        copy->right = cloneSubtree(node->right, copy, source);
    } catch (...) {
        destroy(copy);
        throw;
    }
    return copy;
}

RedBlackTree::RedBlackTree(const RedBlackTree& other) : RedBlackTree() {
    root = cloneSubtree(other.root, nil, other);
    size_ = other.size_;
}

RedBlackTree& RedBlackTree::operator=(const RedBlackTree& other) {
    if (this != &other) {
        RedBlackTree copy(other);
        swap(copy);
    }
    return *this;
}

void RedBlackTree::swap(RedBlackTree& other) noexcept {
    std::swap(root, other.root);
    std::swap(nil, other.nil);
    std::swap(size_, other.size_);
}

RedBlackTree::RedBlackTree(RedBlackTree&& other) noexcept : RedBlackTree() {
    swap(other);
}

RedBlackTree& RedBlackTree::operator=(RedBlackTree&& other) noexcept {
    if (this != &other) {
        // Release this tree's nodes, then hand our old (still valid) sentinel
        // to the moved-from tree so both objects keep separate sentinels.
        clear();
        swap(other);
        other.root = other.nil;
        other.nil->parent = other.nil;
        other.size_ = 0;
    }
    return *this;
}

void RedBlackTree::rotateLeft(Node *x) {
    Node *y = x->right;
    x->right = y->left;
    if (y->left != nil) {
        y->left->parent = x;
    }
    y->parent = x->parent;
    if (x->parent == nil) {
        root = y;
    } else if (x == x->parent->left) {
        x->parent->left = y;
    } else {
        x->parent->right = y;
    }
    y->left = x;
    x->parent = y;
}

void RedBlackTree::rotateRight(Node *y) {
    Node *x = y->left;
    y->left = x->right;
    if (x->right != nil) {
        x->right->parent = y;
    }
    x->parent = y->parent;
    if (y->parent == nil) {
        root = x;
    } else if (y == y->parent->right) {
        y->parent->right = x;
    } else {
        y->parent->left = x;
    }
    x->right = y;
    y->parent = x;
}

void RedBlackTree::fixInsert(Node *k) {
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

Node* RedBlackTree::insert(std::string key, std::string translation, std::string pos) {
    Node *node = new Node(key, translation, pos);
    node->parent = nil;
    node->left = nil;
    node->right = nil;
    node->color = RED;

    Node *y = nil;
    Node *x = this->root;

    while (x != nil) {
        y = x;
        if (node->key == x->key) {
            delete node;
            return x;
        }
        if (node->key < x->key) {
            x = x->left;
        } else {
            x = x->right;
        }
    }

    node->parent = y;
    if (y == nil) {
        root = node;
    } else if (node->key < y->key) {
        y->left = node;
    } else {
        y->right = node;
    }

    if (node->parent == nil) {
        node->color = BLACK;
    } else if (node->parent->parent != nil) {
        fixInsert(node);
    }
    ++size_;
    return node;
}

void RedBlackTree::transplant(Node *u, Node *v) {
    if (u->parent == nil) {
        root = v;
    } else if (u == u->parent->left) {
        u->parent->left = v;
    } else {
        u->parent->right = v;
    }
    v->parent = u->parent;
}

Node* RedBlackTree::minimum(Node *node) const {
    while (node->left != nil) {
        node = node->left;
    }
    return node;
}

void RedBlackTree::fixDelete(Node *x) {
    while (x != root && x->color == BLACK) {
        if (x == x->parent->left) {
            Node *w = x->parent->right;
            if (w->color == RED) {
                w->color = BLACK;
                x->parent->color = RED;
                rotateLeft(x->parent);
                w = x->parent->right;
            }
            if (w->left->color == BLACK && w->right->color == BLACK) {
                w->color = RED;
                x = x->parent;
            } else {
                if (w->right->color == BLACK) {
                    w->left->color = BLACK;
                    w->color = RED;
                    rotateRight(w);
                    w = x->parent->right;
                }
                w->color = x->parent->color;
                x->parent->color = BLACK;
                w->right->color = BLACK;
                rotateLeft(x->parent);
                x = root;
            }
        } else {
            Node *w = x->parent->left;
            if (w->color == RED) {
                w->color = BLACK;
                x->parent->color = RED;
                rotateRight(x->parent);
                w = x->parent->left;
            }
            if (w->right->color == BLACK && w->left->color == BLACK) {
                w->color = RED;
                x = x->parent;
            } else {
                if (w->left->color == BLACK) {
                    w->right->color = BLACK;
                    w->color = RED;
                    rotateLeft(w);
                    w = x->parent->left;
                }
                w->color = x->parent->color;
                x->parent->color = BLACK;
                w->left->color = BLACK;
                rotateRight(x->parent);
                x = root;
            }
        }
    }
    x->color = BLACK;
}

bool RedBlackTree::remove(const std::string& key) {
    Node *z = search(key);
    if (z == nil) return false;

    Node *y = z;
    Node *x = nil;
    Color yOriginalColor = y->color;

    if (z->left == nil) {
        x = z->right;
        transplant(z, z->right);
    } else if (z->right == nil) {
        x = z->left;
        transplant(z, z->left);
    } else {
        y = minimum(z->right);
        yOriginalColor = y->color;
        x = y->right;
        if (y->parent == z) {
            x->parent = y;
        } else {
            transplant(y, y->right);
            y->right = z->right;
            y->right->parent = y;
        }
        transplant(z, y);
        y->left = z->left;
        y->left->parent = y;
        y->color = z->color;
    }

    delete z;
    --size_;
    if (yOriginalColor == BLACK) {
        fixDelete(x);
    }
    return true;
}

Node* RedBlackTree::search(std::string key) const {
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

void RedBlackTree::prefixSearchHelper(Node *node, const std::string& prefix, std::vector<Node*>& results, std::size_t limit) const {
    if (node == nil || results.size() >= limit) return;
    if (node->key.compare(0, prefix.size(), prefix) == 0) {
        prefixSearchHelper(node->left, prefix, results, limit);
        if (results.size() < limit) results.push_back(node);
        prefixSearchHelper(node->right, prefix, results, limit);
    } else if (node->key < prefix) {
        prefixSearchHelper(node->right, prefix, results, limit);
    } else {
        prefixSearchHelper(node->left, prefix, results, limit);
    }
}

std::vector<Node*> RedBlackTree::prefixSearch(const std::string& prefix, std::size_t limit) const {
    std::vector<Node*> results;
    if (limit != 0) prefixSearchHelper(root, prefix, results, limit);
    return results;
}

bool RedBlackTree::isNil(Node* node) const {
    return node == nil;
}

Node* RedBlackTree::getRoot() {
    return root;
}
