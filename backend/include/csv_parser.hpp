#ifndef CSV_PARSER_HPP
#define CSV_PARSER_HPP

#include <string>
#include <vector>

struct DictionaryEntry {
    int no = 0;
    std::string indonesian;
    std::string toba_batak;
    std::string kelas_kata;
    std::string makna;
    std::string penggunaan;
};

class CSVParser {
public:
    // Returns an empty vector and sets error when the file/schema/records are invalid.
    static std::vector<DictionaryEntry> parse(const std::string& filename, std::string& error);
};

#endif // CSV_PARSER_HPP
