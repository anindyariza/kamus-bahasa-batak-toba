#ifndef DICTIONARY_HPP
#define DICTIONARY_HPP

#include "csv_parser.hpp"
#include "rbt.hpp"
#include <string>
#include <vector>

// Hasil pencarian yang siap dikirim ke API.
struct EntryView {
    const DictionaryEntry* entry = nullptr;
    std::string key;
    std::string translation;
    std::string part_of_speech;
    std::vector<std::string> batak_alternatives;
    std::vector<const DictionaryEntry*> matches;
};

class Dictionary {
public:
    bool load(const std::string& csvPath, std::string& error);
    bool find(const std::string& query, const std::string& direction, EntryView& result) const;
    bool entryAt(std::size_t index, const std::string& direction, EntryView& result) const;
    std::vector<std::string> suggest(const std::string& prefix, const std::string& direction, std::size_t limit = 6) const;
    std::vector<std::string> suggestFallback(const std::string& query, const std::string& direction, std::size_t limit = 6) const;
    bool empty() const { return entries_.empty(); }
    std::size_t size() const { return entries_.size(); }
    std::size_t batakKeyCount() const { return batakToIndo_.size(); }
    std::size_t indoKeyCount() const { return indoToBatak_.size(); }
    const std::vector<DictionaryEntry>& entries() const { return entries_; }

private:
    std::vector<DictionaryEntry> entries_;
    RedBlackTree batakToIndo_;
    RedBlackTree indoToBatak_;
};

std::string normalize(const std::string& value);

#endif
