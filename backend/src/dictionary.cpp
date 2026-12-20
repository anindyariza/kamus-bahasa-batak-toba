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

std::size_t commonPrefixLength(const std::string& left, const std::string& right) {
    std::size_t length = 0;
    while (length < left.size() && length < right.size() && left[length] == right[length]) ++length;
    return length;
}

std::size_t distanceTo(std::size_t left, std::size_t right) {
    return left > right ? left - right : right - left;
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

bool Dictionary::entryAt(std::size_t index, const std::string& direction, EntryView& result) const {
    if (index >= entries_.size()) return false;
    const DictionaryEntry& entry = entries_[index];
    const std::string& key = direction == "id-bt" ? entry.indonesian : entry.toba_batak;
    return find(key, direction, result);
}

std::vector<std::string> Dictionary::suggestFallback(const std::string& query, const std::string& direction, std::size_t limit) const {
    std::vector<std::string> candidates;
    if (limit == 0) return candidates;
    const std::string cleaned = normalize(query);
    if (cleaned.empty()) return candidates;

    const RedBlackTree& tree = direction == "id-bt" ? indoToBatak_ : batakToIndo_;
    const auto exists = [&](const std::string& word) {
        if (word.empty() || word == cleaned) return false;
        Node* node = tree.search(word);
        return !tree.isNil(node) && !node->payloads.empty();
    };
    const auto collect = [&](const std::string& word) {
        if (!exists(word)) return;
        if (std::find(candidates.begin(), candidates.end(), word) == candidates.end())
            candidates.push_back(word);
    };

    // Words one edit away from the query (insert, substitute, swap, delete).
    for (std::size_t index = 0; index <= cleaned.size(); ++index) {
        for (char letter = 'a'; letter <= 'z'; ++letter) {
            std::string inserted = cleaned;
            inserted.insert(inserted.begin() + static_cast<std::ptrdiff_t>(index), letter);
            collect(inserted);
        }
    }
    for (std::size_t index = 0; index < cleaned.size(); ++index) {
        for (char letter = 'a'; letter <= 'z'; ++letter) {
            if (letter == cleaned[index]) continue;
            std::string replaced = cleaned;
            replaced[index] = letter;
            collect(replaced);
        }
    }
    for (std::size_t index = 0; index + 1 < cleaned.size(); ++index) {
        if (cleaned[index] == cleaned[index + 1]) continue;
        std::string swapped = cleaned;
        std::swap(swapped[index], swapped[index + 1]);
        collect(swapped);
    }
    for (std::size_t index = 0; index < cleaned.size(); ++index) {
        collect(cleaned.substr(0, index) + cleaned.substr(index + 1));
    }

    // If no near spelling exists, fall back to the longest prefix that has matches.
    if (candidates.empty() && cleaned.size() >= 3) {
        for (std::size_t length = cleaned.size() - 1; length >= 2; --length) {
            const auto words = suggest(cleaned.substr(0, length), direction, limit);
            for (const auto& word : words) collect(word);
            if (!candidates.empty()) break;
        }
    }

    std::sort(candidates.begin(), candidates.end(), [&](const std::string& left, const std::string& right) {
        const std::size_t leftPrefix = commonPrefixLength(left, cleaned);
        const std::size_t rightPrefix = commonPrefixLength(right, cleaned);
        if (leftPrefix != rightPrefix) return leftPrefix > rightPrefix;
        const std::size_t leftDelta = distanceTo(left.size(), cleaned.size());
        const std::size_t rightDelta = distanceTo(right.size(), cleaned.size());
        if (leftDelta != rightDelta) return leftDelta < rightDelta;
        return left < right;
    });
    if (candidates.size() > limit) candidates.resize(limit);
    return candidates;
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
