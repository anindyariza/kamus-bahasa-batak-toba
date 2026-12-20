#include "../include/csv_parser.hpp"
#include "../include/dictionary.hpp"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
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
    require(tree.empty() && tree.size() == 0, "new tree is empty");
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

void testRemoval() {
    RedBlackTree tree;
    constexpr int count = 200;
    std::vector<std::string> keys;
    for (int i = 0; i < count; ++i) {
        keys.push_back("key-" + std::to_string(i));
        tree.insert(keys.back(), "translation");
    }
    require(tree.validate() && tree.size() == keys.size(), "tree valid before removals");

    for (int i = 0; i < count; i += 2) {
        require(tree.remove(keys[i]), "remove existing key " + keys[i]);
        require(tree.validate(), "RBT invariants after removing " + keys[i]);
        require(tree.isNil(tree.search(keys[i])), "removed key is gone: " + keys[i]);
    }
    require(tree.size() == count / 2, "size updates after removals");
    for (int i = 1; i < count; i += 2)
        require(!tree.isNil(tree.search(keys[i])), "remaining key survives: " + keys[i]);
    require(!tree.remove("key-does-not-exist"), "removing a missing key returns false");
    require(tree.validate() && tree.size() == count / 2, "failed removal does not change tree");

    for (int i = 1; i < count; i += 2) {
        require(tree.remove(keys[i]), "remove remaining key " + keys[i]);
        require(tree.validate(), "RBT invariants after removing " + keys[i]);
    }
    require(tree.empty() && tree.size() == 0, "tree is empty after removing every key");
    require(tree.validate(), "empty tree is valid");
}

void testRemovalFuzz() {
    std::mt19937 rng(424242);
    for (int round = 0; round < 15; ++round) {
        RedBlackTree tree;
        std::vector<std::string> keys;
        for (int i = 0; i < 120; ++i) {
            keys.push_back("k" + std::to_string(round) + "-" + std::to_string(i));
            tree.insert(keys.back(), "translation");
            if (i % 11 == 0) require(tree.validate(), "RBT valid during random insert");
        }
        std::shuffle(keys.begin(), keys.end(), rng);
        for (std::size_t i = 0; i < keys.size(); ++i) {
            require(tree.remove(keys[i]), "random removal removes existing key");
            require(tree.validate(), "RBT valid after random removal");
            require(tree.isNil(tree.search(keys[i])), "random removal removes only the target key");
            require(tree.size() == keys.size() - i - 1, "size matches after random removal");
        }
        require(tree.empty() && tree.validate(), "random removal empties the tree");
    }
}

void testCopyAndMove() {
    RedBlackTree tree;
    tree.insert("b", "vb");
    tree.insert("a", "va");
    tree.insert("c", "vc");

    RedBlackTree copy(tree);
    require(copy.validate() && copy.size() == 3, "copy constructor copies a valid tree");
    require(copy.remove("b") && copy.validate() && copy.size() == 2, "copy is mutable");
    require(!tree.isNil(tree.search("b")), "copying does not modify the source tree");

    RedBlackTree assigned;
    assigned.insert("old", "value");
    assigned = tree;
    require(assigned.validate() && assigned.size() == 3, "copy assignment replaces the tree");
    require(!assigned.isNil(assigned.search("b")), "copy assignment copies the source keys");
    require(assigned.isNil(assigned.search("old")), "copy assignment drops old keys");

    RedBlackTree moved(std::move(copy));
    require(moved.validate() && moved.size() == 2, "move constructor transfers the tree");
    require(copy.validate() && copy.empty(), "moved-from tree stays valid and empty");
    copy.insert("z", "vz");
    require(copy.validate() && copy.size() == 1, "moved-from tree is reusable");

    RedBlackTree moveAssigned;
    moveAssigned.insert("old", "value");
    moveAssigned = std::move(moved);
    require(moveAssigned.validate() && moveAssigned.size() == 2, "move assignment transfers the tree");
    require(moveAssigned.isNil(moveAssigned.search("old")), "move assignment drops old keys");
    require(moved.validate() && moved.empty(), "move-assigned source stays valid and empty");
    require(!tree.isNil(tree.search("a")) && tree.validate(), "independent trees stay intact");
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

        const auto limited = tree.prefixSearch(prefix, 2);
        require(limited.size() == std::min<std::size_t>(2, actual.size()),
                "prefix search respects limit for '" + prefix + "'");
        for (std::size_t i = 0; i < limited.size(); ++i)
            require(limited[i]->key == actual[i], "limited prefix search keeps sorted order");
    }
}

void testPrefixFuzz() {
    std::mt19937 rng(2026);
    const std::string alphabet = "abc";
    RedBlackTree tree;
    std::vector<std::string> keys;
    for (int i = 0; i < 250; ++i) {
        std::string key;
        const int length = 1 + static_cast<int>(rng() % 7);
        for (int j = 0; j < length; ++j) key += alphabet[rng() % alphabet.size()];
        if (std::find(keys.begin(), keys.end(), key) != keys.end()) continue;
        keys.push_back(key);
        tree.insert(key, "translation");
    }
    require(tree.validate() && tree.size() == keys.size(), "fuzz tree is valid");
    for (int i = 0; i < 80; ++i) {
        const std::string& source = keys[rng() % keys.size()];
        const std::string prefix = source.substr(0, 1 + rng() % std::min<std::size_t>(3, source.size()));
        std::vector<std::string> actual;
        for (const Node* node : tree.prefixSearch(prefix)) actual.push_back(node->key);
        require(actual == bruteForcePrefix(keys, prefix), "fuzz prefix search matches brute force");
        const std::size_t limit = 1 + rng() % 4;
        const auto limited = tree.prefixSearch(prefix, limit);
        require(limited.size() == std::min(limit, actual.size()), "fuzz prefix limit is respected");
    }
}

void writeFile(const std::filesystem::path& path, const std::string& content) {
    std::ofstream file(path, std::ios::binary);
    file << content;
}

void testParserValidation() {
    const auto dir = std::filesystem::temp_directory_path();
    const std::string header = "no,indonesian,toba_batak,kelas_kata,makna,penggunaan\n";
    std::string error;

    const auto wrongHeader = dir / "kamus-invalid-header.csv";
    writeFile(wrongHeader, "no,indonesian,toba_batak\n0,air,aek\n");
    require(CSVParser::parse(wrongHeader.string(), error).empty(), "parser rejects legacy/wrong schema");
    require(!error.empty(), "parser explains invalid schema");
    std::filesystem::remove(wrongHeader);

    const auto wrongColumns = dir / "kamus-invalid-columns.csv";
    writeFile(wrongColumns, header + "0,air,aek,Nomina,makna\n");
    require(CSVParser::parse(wrongColumns.string(), error).empty(), "parser rejects wrong column count");
    std::filesystem::remove(wrongColumns);

    const auto badQuote = dir / "kamus-invalid-quote.csv";
    writeFile(badQuote, header + "0,air,aek,Nomina,\"makna,penggunaan\n");
    require(CSVParser::parse(badQuote.string(), error).empty(), "parser rejects unmatched quote");
    std::filesystem::remove(badQuote);

    const auto missingFile = dir / "kamus-file-tidak-ada.csv";
    require(CSVParser::parse(missingFile.string(), error).empty(), "parser rejects a missing file");
    require(!error.empty(), "missing file produces an error message");

    const auto multiline = dir / "kamus-multiline.csv";
    writeFile(multiline, header + "7,air,aek,Nomina,\"makna baris satu\nmakna baris dua\",\"dipakai \"\"sehari-hari\"\"\"\n");
    const auto parsed = CSVParser::parse(multiline.string(), error);
    require(parsed.size() == 1 && parsed.front().no == 7, "parser reads a valid multiline record");
    require(parsed.front().makna == "makna baris satu\nmakna baris dua", "multiline meaning keeps its newline");
    require(parsed.front().penggunaan == "dipakai \"sehari-hari\"", "escaped quotes are decoded");
    std::filesystem::remove(multiline);

    const auto blankLines = dir / "kamus-blank-lines.csv";
    writeFile(blankLines, header + "\n   \n8,air,aek,Nomina,makna satu,penggunaan satu\n\t\n9,api,api,Nomina,makna dua,penggunaan dua\n\n");
    const auto cleaned = CSVParser::parse(blankLines.string(), error);
    require(cleaned.size() == 2, "parser skips empty and whitespace-only lines");
    require(cleaned.front().no == 8 && cleaned.back().no == 9, "parser keeps records around blank lines");
    std::filesystem::remove(blankLines);
}

void testDictionary(const std::string& csvPath) {
    Dictionary dictionary;
    std::string error;
    require(dictionary.load(csvPath, error), "dictionary loads dataset: " + error);
    require(dictionary.size() > 0, "dictionary has entries");

    EntryView result;
    require(dictionary.find("ABU", "bt-id", result), "case-insensitive Batak lookup");
    require(result.key == "abu", "Batak lookup returns key");
    require(result.entry->makna.find("Serapan dari bahasa Indonesia") != std::string::npos,
            "CSV v2 meaning is mapped to makna");
    require(result.entry->penggunaan.find("percakapan umum") != std::string::npos,
            "CSV v2 usage is mapped to penggunaan");
    require(result.entry->kelas_kata == "Nomina", "CSV v2 part of speech is mapped");

    require(dictionary.find("abu", "id-bt", result), "Indonesian lookup succeeds");
    require(result.translation.find("orbuk") != std::string::npos &&
            result.translation.find("sirabun") != std::string::npos &&
            result.translation.find("sorbuk") != std::string::npos,
            "one Indonesian key returns all Batak equivalents");
    require(result.matches.size() >= 4, "one Indonesian key exposes every matched row");
    require(result.matches.front()->makna != result.matches.back()->makna,
            "matched rows keep their own meaning data");
    require(dictionary.find("paman", "id-bt", result) && result.translation == "tulang",
            "Indonesian paman maps to Batak tulang");
    require(!dictionary.find("mamorso", "id-bt", result), "a Batak word is not an Indonesian key");
    require(dictionary.find("mamorso", "bt-id", result), "the same Batak word resolves in bt-id");
    require(!dictionary.find("kata-tidak-ada", "bt-id", result), "unknown word misses");

    require(dictionary.suggest("ab", "bt-id", 100).size() > 0, "dictionary suggestions work");
    const auto limited = dictionary.suggest("", "bt-id", 3);
    require(limited.size() == 3, "suggestion limit is respected");

    const auto typoBatak = dictionary.suggestFallback("hors", "bt-id", 5);
    require(std::find(typoBatak.begin(), typoBatak.end(), "horas") != typoBatak.end(),
            "fallback suggests horas for hors");
    const auto typoIndo = dictionary.suggestFallback("pman", "id-bt", 5);
    require(std::find(typoIndo.begin(), typoIndo.end(), "paman") != typoIndo.end(),
            "fallback suggests paman for pman");
    require(dictionary.suggestFallback("", "bt-id", 5).empty(), "fallback returns empty for empty query");
    require(dictionary.suggestFallback("zzzzzz", "bt-id", 5).empty(), "fallback returns empty for nonsense");

    const auto uniqueBatak = [&]() {
        std::vector<std::string> keys;
        for (const auto& entry : dictionary.entries()) keys.push_back(normalize(entry.toba_batak));
        std::sort(keys.begin(), keys.end());
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
        return keys.size();
    }();
    const auto uniqueIndo = [&]() {
        std::vector<std::string> keys;
        for (const auto& entry : dictionary.entries()) keys.push_back(normalize(entry.indonesian));
        std::sort(keys.begin(), keys.end());
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
        return keys.size();
    }();
    require(dictionary.batakKeyCount() == uniqueBatak, "Batak tree has one node per unique key");
    require(dictionary.indoKeyCount() == uniqueIndo, "Indonesian tree has one node per unique key");

    for (const auto& entry : dictionary.entries()) {
        EntryView byBatak;
        require(dictionary.find(entry.toba_batak, "bt-id", byBatak), "every Batak row is indexed");
        require(std::any_of(byBatak.matches.begin(), byBatak.matches.end(),
                            [&](const DictionaryEntry* match) { return match->no == entry.no; }),
                "Batak lookup exposes the original row number");
        EntryView byIndo;
        require(dictionary.find(entry.indonesian, "id-bt", byIndo), "every Indonesian row is indexed");
        require(std::any_of(byIndo.matches.begin(), byIndo.matches.end(),
                            [&](const DictionaryEntry* match) { return match->no == entry.no; }),
                "Indonesian lookup exposes the original row number");
    }

    EntryView randomView;
    require(dictionary.entryAt(0, "bt-id", randomView), "entryAt selects the first row");
    require(!randomView.matches.empty(), "entryAt fills matches");
    require(dictionary.entryAt(dictionary.size() - 1, "id-bt", randomView), "entryAt selects the last row");
    require(!dictionary.entryAt(dictionary.size(), "bt-id", randomView), "entryAt rejects out-of-range index");
}
}  // namespace

int main(int argc, char** argv) {
    testTree({});
    testTree({"one"});
    testTree({"a", "b", "c", "d", "e", "f", "g", "h", "i"});
    testTree({"i", "h", "g", "f", "e", "d", "c", "b", "a"});
    testRemoval();
    testRemovalFuzz();
    testCopyAndMove();
    testPrefixSearch();
    testPrefixFuzz();
    testParserValidation();
    testDictionary(argc > 1 ? argv[1] : "data/toba_batak_dengan_keterangan-v2.csv");
    std::cout << "All backend tests passed.\n";
}
