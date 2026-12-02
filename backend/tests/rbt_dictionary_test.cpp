#include "../include/dictionary.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {
void require(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

void testTree(const std::vector<std::string>& keys) {
    RedBlackTree tree;
    for (const auto& key : keys) {
        tree.insert(key, "translation");
        require(tree.validate(), "RBT invariants after inserting " + key);
    }
    require(tree.size() == keys.size(), "RBT size matches inserted unique keys");
    if (keys.empty()) return;

    for (const auto& key : keys)
        require(!tree.isNil(tree.search(key)), "RBT search finds " + key);

    const std::size_t sizeBeforeDuplicate = tree.size();
    Node* original = tree.search(keys.front());
    Node* duplicate = tree.insert(keys.front(), "another translation");
    require(original == duplicate, "duplicate insertion returns original node");
    require(tree.size() == sizeBeforeDuplicate, "duplicate insertion doesn't grow tree");
    require(original->translation == "translation", "duplicate insertion doesn't overwrite translation");
    require(tree.validate(), "RBT invariants after duplicate insertion");
}

std::vector<std::string> bruteForcePrefix(const std::vector<std::string>& keys, const std::string& prefix) {
    std::vector<std::string> matches;
    for (const auto& key : keys)
        if (key.compare(0, prefix.size(), prefix) == 0) matches.push_back(key);
    std::sort(matches.begin(), matches.end());
    return matches;
}

void testPrefixSearch() {
    const std::vector<std::string> keys = {"aa", "ab", "aba", "abb", "ac", "b", "ba", "c", "cab", "cb"};
    RedBlackTree tree;
    for (const auto& key : keys) tree.insert(key, "translation");

    for (const std::string prefix : {"", "a", "ab", "abb", "b", "c", "ca", "zz"}) {
        std::vector<std::string> actual;
        for (const Node* node : tree.prefixSearch(prefix)) actual.push_back(node->key);
        require(actual == bruteForcePrefix(keys, prefix), "prefix search matches brute force for '" + prefix + "'");
    }
}

void testDictionary(const std::string& csvPath) {
    Dictionary dictionary;
    std::string error;
    require(dictionary.load(csvPath, error), "dictionary loads dataset: " + error);
    require(dictionary.size() > 0, "dictionary has entries");

    EntryView result;
    require(dictionary.find("Aek", "bt-id", result), "case-insensitive Batak lookup");
    require(result.key == "aek" && result.translation == "air", "Batak lookup returns Indonesian translation");

    require(dictionary.find(" AIR ", "id-bt", result), "lookup trims whitespace and ignores case");
    require(result.key == "air" && result.translation == "aek", "Indonesian lookup returns Batak word");
    require(!dictionary.find("kata-tidak-ada", "bt-id", result), "unknown word misses");

    // Two dataset rows share the Batak key but have different senses.
    require(dictionary.find("amangboru", "bt-id", result), "duplicate Batak key is searchable");
    require(result.translation.find("adik dari ayah") != std::string::npos &&
            result.translation.find("suami dari saudara perempuan ayah") != std::string::npos,
            "duplicate Batak key merges all senses");

    // Two Batak words share one Indonesian meaning, so the reverse result lists both.
    require(dictionary.find("rumahnya", "id-bt", result), "shared Indonesian meaning is searchable");
    require(result.translation.find("bagasni") != std::string::npos &&
            result.translation.find("jabuna") != std::string::npos,
            "shared Indonesian meaning lists every Batak word");

    require(dictionary.suggest("a", "bt-id", 100).size() > 0, "dictionary suggestions work");
    const auto limited = dictionary.suggest("", "bt-id", 3);
    require(limited.size() == 3, "suggestion limit is respected");
}
}

int main(int argc, char** argv) {
    testTree({});
    testTree({"one"});
    testTree({"a", "b", "c", "d", "e", "f", "g", "h", "i"});
    testTree({"i", "h", "g", "f", "e", "d", "c", "b", "a"});
    testPrefixSearch();
    testDictionary(argc > 1 ? argv[1] : "data/kosakata_bahasa_batak_toba.csv");
    std::cout << "All backend tests passed.\n";
}
