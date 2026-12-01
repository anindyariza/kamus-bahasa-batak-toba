#include "../include/rbt.hpp"
#include <iostream>

int main() {
    RedBlackTree rbt;
    rbt.insert("horas", "selamat");
    rbt.insert("ulos", "kain adat");
    rbt.insert("gondang", "musik tradisional");
    rbt.insert("tortor", "tarian adat");

    std::cout << "Testing RBT Search:" << std::endl;
    Node* res = rbt.search("horas");
    if (!rbt.isNil(res)) {
        std::cout << "Found: " << res->key << " -> " << res->translation << std::endl;
    }

    std::cout << "\nTesting Prefix Search ('to'):" << std::endl;
    std::vector<Node*> results = rbt.prefixSearch("to");
    for (auto node : results) {
        std::cout << node->key << std::endl;
    }

    return 0;
}
