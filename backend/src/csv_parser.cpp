#include "../include/csv_parser.hpp"

#include <cctype>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

namespace {
std::string trim(const std::string& value) {
    std::size_t begin = 0;
    while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin]))) ++begin;
    std::size_t end = value.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1]))) --end;
    return value.substr(begin, end - begin);
}

enum class RecordStatus { Valid, Incomplete, Invalid };

RecordStatus parseRecord(const std::string& record, std::vector<std::string>& fields) {
    fields.clear();
    std::string field;
    bool quoted = false;
    bool afterQuote = false;

    for (std::size_t i = 0; i < record.size(); ++i) {
        const char c = record[i];
        if (quoted) {
            if (c == '"') {
                if (i + 1 < record.size() && record[i + 1] == '"') {
                    field += '"';
                    ++i;
                } else {
                    quoted = false;
                    afterQuote = true;
                }
            } else {
                field += c;
            }
        } else if (c == ',') {
            fields.push_back(trim(field));
            field.clear();
            afterQuote = false;
        } else if (c == '"') {
            if (!trim(field).empty() || afterQuote) return RecordStatus::Invalid;
            field.clear();
            quoted = true;
        } else {
            if (afterQuote && !std::isspace(static_cast<unsigned char>(c))) return RecordStatus::Invalid;
            if (!afterQuote) field += c;
        }
    }

    if (quoted) return RecordStatus::Incomplete;
    fields.push_back(trim(field));
    return RecordStatus::Valid;
}

bool parseInteger(const std::string& value, int& result) {
    if (value.empty()) return false;
    int parsed = 0;
    for (unsigned char c : value) {
        if (!std::isdigit(c)) return false;
        if (parsed > (2147483647 - (c - '0')) / 10) return false;
        parsed = parsed * 10 + (c - '0');
    }
    result = parsed;
    return true;
}

bool appendPhysicalLine(std::ifstream& file, std::string& record) {
    std::string line;
    if (!std::getline(file, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (!record.empty()) record += '\n';
    record += line;
    return true;
}
}

std::vector<DictionaryEntry> CSVParser::parse(const std::string& filename, std::string& error) {
    std::vector<DictionaryEntry> entries;
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        error = "Tidak dapat membuka file CSV: " + filename;
        return entries;
    }

    std::string header;
    if (!std::getline(file, header)) {
        error = "File CSV kosong: " + filename;
        return entries;
    }
    if (header.size() >= 3 && static_cast<unsigned char>(header[0]) == 0xEF &&
        static_cast<unsigned char>(header[1]) == 0xBB && static_cast<unsigned char>(header[2]) == 0xBF)
        header.erase(0, 3);
    if (!header.empty() && header.back() == '\r') header.pop_back();

    std::vector<std::string> headers;
    if (parseRecord(header, headers) != RecordStatus::Valid || headers != std::vector<std::string>{
            "no", "indonesian", "toba_batak", "kelas_kata", "makna", "penggunaan"}) {
        error = "Header CSV tidak sesuai; wajib: no,indonesian,toba_batak,kelas_kata,makna,penggunaan";
        return entries;
    }

    std::size_t rowNumber = 1;
    std::string record;
    while (appendPhysicalLine(file, record)) {
        ++rowNumber;
        std::vector<std::string> fields;
        RecordStatus status = parseRecord(record, fields);
        while (status == RecordStatus::Incomplete) {
            if (file.eof()) {
                error = "CSV memiliki kutip tidak valid pada record yang dimulai di baris " + std::to_string(rowNumber);
                return {};
            }
            record += '\n';
            std::string continuation;
            if (!std::getline(file, continuation)) {
                error = "CSV memiliki kutip tidak valid pada record yang dimulai di baris " + std::to_string(rowNumber);
                return {};
            }
            ++rowNumber;
            if (!continuation.empty() && continuation.back() == '\r') continuation.pop_back();
            record += continuation;
            status = parseRecord(record, fields);
        }
        if (status == RecordStatus::Invalid) {
            error = "Format kutip CSV tidak valid pada record di sekitar baris " + std::to_string(rowNumber);
            return {};
        }
        if (trim(record).empty()) {
            record.clear();
            continue;
        }
        if (fields.size() != 6) {
            error = "Jumlah kolom CSV salah pada record di sekitar baris " + std::to_string(rowNumber) +
                    ": diharapkan 6, ditemukan " + std::to_string(fields.size());
            return {};
        }

        DictionaryEntry entry;
        if (!parseInteger(fields[0], entry.no) || fields[1].empty() || fields[2].empty() || fields[3].empty()) {
            error = "Nilai wajib atau kolom no tidak valid pada record di sekitar baris " + std::to_string(rowNumber);
            return {};
        }
        entry.indonesian = std::move(fields[1]);
        entry.toba_batak = std::move(fields[2]);
        entry.kelas_kata = std::move(fields[3]);
        entry.makna = std::move(fields[4]);
        entry.penggunaan = std::move(fields[5]);
        entries.push_back(std::move(entry));
        record.clear();
    }

    if (entries.empty()) error = "Dataset CSV tidak memiliki baris data: " + filename;
    else error.clear();
    return entries;
}
