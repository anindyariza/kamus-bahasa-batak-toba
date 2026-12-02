#ifndef CSV_PARSER_HPP
#define CSV_PARSER_HPP

#include <string>
#include <vector>
#include <map>

// Struct to hold a single dictionary entry from the CSV
struct DictionaryEntry {
    std::string abjad;
    std::string lema_pokok;
    std::string entri;
    std::string jenis_entri;
    std::string kelas_kata;
    std::string keterangan_kelas_kata;
    std::string arti_indonesia;
    std::vector<std::string> arti_batak; // arti_1, arti_2, etc.
    int jumlah_arti;
    int halaman;
};

class CSVParser {
public:
    static std::vector<DictionaryEntry> parse(const std::string& filename);

private:
    static std::vector<std::string> split(const std::string& s, char delimiter);
    static std::string trim(const std::string& s);
};

#endif // CSV_PARSER_HPP
