#include "../include/csv_parser.hpp"
#include "../include/dictionary.hpp"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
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

        const auto limited = tree.prefixSearch(prefix, 2);
        require(limited.size() == std::min<std::size_t>(2, actual.size()),
                "prefix search respects limit for '" + prefix + "'");
        for (std::size_t i = 0; i < limited.size(); ++i)
            require(limited[i]->key == actual[i], "limited prefix search keeps sorted order");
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

    const auto multiline = dir / "kamus-multiline.csv";
    writeFile(multiline, header + "7,air,aek,Nomina,\"makna baris satu\nmakna baris dua\",\"dipakai \"\"sehari-hari\"\"\"\n");
    const auto parsed = CSVParser::parse(multiline.string(), error);
    require(parsed.size() == 1 && parsed.front().no == 7, "parser reads a valid multiline record");
    require(parsed.front().makna == "makna baris satu\nmakna baris dua", "multiline meaning keeps its newline");
    require(parsed.front().penggunaan == "dipakai \"sehari-hari\"", "escaped quotes are decoded");
    std::filesystem::remove(multiline);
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
    require(!dictionary.find("kata-tidak-ada", "bt-id", result), "unknown word misses");

    require(dictionary.suggest("ab", "bt-id", 100).size() > 0, "dictionary suggestions work");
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
    testParserValidation();
    testDictionary(argc > 1 ? argv[1] : "data/toba_batak_dengan_keterangan-v2.csv");
    std::cout << "All backend tests passed.\n";
}
