#include "../include/rbt.hpp"
#include <iostream>

RedBlackTree::RedBlackTree() {
    nil = new Node("", "", "");
    nil->color = BLACK;
    nil->left = nil->right = nil->parent = nil;
    root = nil;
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

void RedBlackTree::insert(std::string key, std::string translation, std::string pos) {
    Node *node = new Node(key, translation, pos);
    node->parent = nil;
    node->left = nil;
    node->right = nil;
    node->color = RED;

    Node *y = nil;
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
    if (y == nil) {
        root = node;
    } else if (node->key < y->key) {
        y->left = node;
    } else {
        y->right = node;
    }

    if (node->parent == nil) {
        node->color = BLACK;
        return;
    }

    if (node->parent->parent == nil) {
        return;
    }

    fixInsert(node);
}

Node* RedBlackTree::search(std::string key) {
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

void RedBlackTree::prefixSearchHelper(Node *node, const std::string& prefix, std::vector<Node*>& results) {
    if (node == nil) return;
    
    // Check if node->key starts with prefix
    if (node->key.rfind(prefix, 0) == 0) {
        prefixSearchHelper(node->left, prefix, results);
        results.push_back(node);
        prefixSearchHelper(node->right, prefix, results);
    } else if (node->key > prefix) {
        prefixSearchHelper(node->left, prefix, results);
    } else {
        prefixSearchHelper(node->right, prefix, results);
    }
}

std::vector<Node*> RedBlackTree::prefixSearch(const std::string& prefix) {
    std::vector<Node*> results;
    prefixSearchHelper(root, prefix, results);
    return results;
}

bool RedBlackTree::isNil(Node* node) {
    return node == nil;
}

Node* RedBlackTree::getRoot() {
    return root;
}
