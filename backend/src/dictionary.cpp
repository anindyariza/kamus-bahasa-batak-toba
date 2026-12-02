#include "../include/dictionary.hpp"
#include <algorithm>
#include <cctype>
#include <utility>

namespace {
std::string trim(const std::string& value) {
    std::size_t begin = 0;
    while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin]))) ++begin;
    std::size_t end = value.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1]))) --end;
    return value.substr(begin, end - begin);
}

void appendUnique(std::vector<std::string>& values, const std::string& value) {
    if (value.empty()) return;
    if (std::find(values.begin(), values.end(), value) == values.end())
        values.push_back(value);
}
}

std::string normalize(const std::string& value) {
    std::string result = trim(value);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return result;
}

bool Dictionary::load(const std::string& csvPath, std::string& error) {
    std::vector<DictionaryEntry> loaded = CSVParser::parse(csvPath, error);
    if (loaded.empty()) return false;

    RedBlackTree batakToIndo;
    RedBlackTree indoToBatak;
    for (std::size_t index = 0; index < loaded.size(); ++index) {
        const auto& entry = loaded[index];

        Node* batakNode = batakToIndo.insert(normalize(entry.toba_batak), entry.indonesian, entry.kelas_kata);
        batakNode->payloads.push_back(index);

        Node* indoNode = indoToBatak.insert(normalize(entry.indonesian), entry.toba_batak, entry.kelas_kata);
        if (std::find(indoNode->payloads.begin(), indoNode->payloads.end(), index) == indoNode->payloads.end())
            indoNode->payloads.push_back(index);
    }

    entries_ = std::move(loaded);
    batakToIndo_.swap(batakToIndo);
    indoToBatak_.swap(indoToBatak);
    error.clear();
    return true;
}

bool Dictionary::find(const std::string& query, const std::string& direction, EntryView& result) const {
    const std::string cleaned = normalize(query);
    if (cleaned.empty()) return false;

    const bool idToBatak = direction == "id-bt";
    const RedBlackTree& tree = idToBatak ? indoToBatak_ : batakToIndo_;
    Node* node = tree.search(cleaned);
    if (tree.isNil(node) || node->payloads.empty()) return false;

    result.entry = &entries_[node->payloads.front()];
    result.key = idToBatak ? entries_[node->payloads.front()].indonesian : entries_[node->payloads.front()].toba_batak;
    result.part_of_speech = node->part_of_speech;
    result.batak_alternatives.clear();
    result.matches.clear();

    // Collect every dataset row behind the matched key. The RBT node may merge
    // multiple senses/rows, so derive the display values from all payloads.
    std::vector<std::string> translations;
    for (const std::size_t index : node->payloads) {
        const DictionaryEntry& entry = entries_[index];
        result.matches.push_back(&entry);
        appendUnique(translations, idToBatak ? entry.toba_batak : entry.indonesian);
        if (idToBatak) appendUnique(result.batak_alternatives, entry.toba_batak);
    }
    if (translations.empty()) return false;

    result.translation.clear();
    for (const auto& value : translations) {
        if (!result.translation.empty()) result.translation += "; ";
        result.translation += value;
    }
    return true;
}

std::vector<std::string> Dictionary::suggest(const std::string& prefix, const std::string& direction, std::size_t limit) const {
    const RedBlackTree& tree = direction == "id-bt" ? indoToBatak_ : batakToIndo_;
    std::vector<std::string> result;
    if (limit == 0) return result;
    const std::string normalizedPrefix = normalize(prefix);
    const auto nodes = tree.prefixSearch(normalizedPrefix, limit);
    result.reserve(nodes.size());
    for (const Node* node : nodes) {
        result.push_back(node->key);
        if (result.size() == limit) break;
    }
    return result;
}
