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

bool containsMeaning(const std::string& joined, const std::string& value) {
    const std::string wanted = normalize(value);
    std::size_t start = 0;
    while (start <= joined.size()) {
        const std::size_t separator = joined.find(';', start);
        const std::string part = joined.substr(start, separator == std::string::npos ? std::string::npos : separator - start);
        if (normalize(part) == wanted) return true;
        if (separator == std::string::npos) break;
        start = separator + 1;
    }
    return false;
}

void appendMeaning(std::string& joined, const std::string& value) {
    if (value.empty() || containsMeaning(joined, value)) return;
    if (!joined.empty()) joined += "; ";
    joined += value;
}

template <typename Callback>
void forEachMeaning(const std::string& value, Callback callback) {
    std::size_t start = 0;
    while (start <= value.size()) {
        const std::size_t separator = value.find(';', start);
        const std::string part = trim(value.substr(start, separator == std::string::npos ? std::string::npos : separator - start));
        if (!part.empty()) callback(part);
        if (separator == std::string::npos) break;
        start = separator + 1;
    }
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
    std::vector<DictionaryEntry> loaded = CSVParser::parse(csvPath);
    if (loaded.empty()) {
        error = "Dataset tidak ditemukan atau kosong: " + csvPath;
        return false;
    }

    RedBlackTree batakToIndo;
    RedBlackTree indoToBatak;
    for (std::size_t index = 0; index < loaded.size(); ++index) {
        const auto& entry = loaded[index];
        if (entry.entri.empty()) continue;

        std::string indonesian;
        appendMeaning(indonesian, entry.arti_indonesia);
        for (const auto& meaning : entry.arti_batak) appendMeaning(indonesian, meaning);

        Node* batakNode = batakToIndo.insert(normalize(entry.entri), indonesian, entry.keterangan_kelas_kata);
        for (const auto& meaning : entry.arti_batak) appendMeaning(batakNode->translation, meaning);
        batakNode->payloads.push_back(index);

        auto addIndonesianKey = [&](const std::string& raw) {
            forEachMeaning(raw, [&](const std::string& meaning) {
                Node* indoNode = indoToBatak.insert(normalize(meaning), entry.entri, entry.keterangan_kelas_kata);
                appendMeaning(indoNode->translation, entry.entri);
                if (std::find(indoNode->payloads.begin(), indoNode->payloads.end(), index) == indoNode->payloads.end())
                    indoNode->payloads.push_back(index);
            });
        };
        addIndonesianKey(entry.arti_indonesia);
        for (const auto& alternative : entry.arti_batak) addIndonesianKey(alternative);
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

    const RedBlackTree& tree = direction == "id-bt" ? indoToBatak_ : batakToIndo_;
    Node* node = tree.search(cleaned);
    if (tree.isNil(node) || node->payloads.empty()) return false;

    const std::size_t index = node->payloads.front();
    if (index >= entries_.size()) return false;
    result.entry = &entries_[index];
    result.key = node->key;
    result.translation = node->translation;
    result.part_of_speech = node->part_of_speech.empty()
        ? entries_[index].keterangan_kelas_kata
        : node->part_of_speech;
    return true;
}

std::vector<std::string> Dictionary::suggest(const std::string& prefix, const std::string& direction, std::size_t limit) const {
    const RedBlackTree& tree = direction == "id-bt" ? indoToBatak_ : batakToIndo_;
    std::vector<std::string> result;
    if (limit == 0) return result;
    const std::string normalizedPrefix = normalize(prefix);
    const auto nodes = tree.prefixSearch(normalizedPrefix);
    result.reserve(std::min(limit, nodes.size()));
    for (const Node* node : nodes) {
        result.push_back(node->key);
        if (result.size() == limit) break;
    }
    return result;
}
