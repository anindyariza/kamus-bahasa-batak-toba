#include "../include/csv_parser.hpp"
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <algorithm>

std::string CSVParser::trim(const std::string& s) {
    auto start = s.begin();
    while (start != s.end() && std::isspace(static_cast<unsigned char>(*start))) ++start;
    auto end = s.end();
    while (end != start && std::isspace(static_cast<unsigned char>(*(end - 1)))) --end;
    return std::string(start, end);
}

std::vector<std::string> CSVParser::split(const std::string& s, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    bool inQuotes = false;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const char c = s[i];
        if (c == '"') {
            if (inQuotes && i + 1 < s.size() && s[i + 1] == '"') {
                token += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == delimiter && !inQuotes) {
            tokens.push_back(trim(token));
            token.clear();
        } else {
            token += c;
        }
    }
    tokens.push_back(trim(token));
    return tokens;
}

std::vector<DictionaryEntry> CSVParser::parse(const std::string& filename) {
    std::vector<DictionaryEntry> entries;
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open CSV file: " << filename << std::endl;
        return entries;
    }

    std::string line;
    if (!std::getline(file, line)) return entries;
    // Strip UTF-8 BOM if present.
    if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB && static_cast<unsigned char>(line[2]) == 0xBF)
        line.erase(0, 3);

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        const auto tokens = split(line, ',');
        if (tokens.size() < 13) continue;
        DictionaryEntry entry{};
        entry.abjad = tokens[0];
        entry.lema_pokok = tokens[1];
        entry.entri = tokens[2];
        entry.jenis_entri = tokens[3];
        entry.kelas_kata = tokens[4];
        entry.keterangan_kelas_kata = tokens[5];
        entry.arti_indonesia = tokens[6];
        for (std::size_t i = 7; i <= 10; ++i)
            if (!tokens[i].empty()) entry.arti_batak.push_back(tokens[i]);
        try {
            entry.jumlah_arti = tokens[11].empty() ? 0 : std::stoi(tokens[11]);
            entry.halaman = tokens[12].empty() ? 0 : std::stoi(tokens[12]);
        } catch (...) {
            entry.jumlah_arti = 0;
            entry.halaman = 0;
        }
        entries.push_back(std::move(entry));
    }
    return entries;
}
