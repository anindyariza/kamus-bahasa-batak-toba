#include "../include/rbt.hpp"
#include "../include/csv_parser.hpp"
#include <iostream>

int main() {
    RedBlackTree batakToIndoRbt;
    RedBlackTree indToBatakRbt;
    
    std::string csvPath = "data/kosakata_bahasa_batak_toba.csv";
    std::vector<DictionaryEntry> entries = CSVParser::parse(csvPath);
    
    if (entries.empty()) {
        std::cerr << "Failed to load CSV dataset!" << std::endl;
        return 1;
    }

    for (const auto& entry : entries) {
        // Batak -> Indo tree
        batakToIndoRbt.insert(
            entry.entri, entry.lema_pokok, entry.entri, entry.jenis_entri,
            entry.kelas_kata, entry.keterangan_kelas_kata, entry.arti_indonesia,
            entry.arti_batak, entry.jumlah_arti, entry.halaman
        );
        
        // Indo -> Batak tree (key is arti_indonesia)
        indToBatakRbt.insert(
            entry.arti_indonesia, entry.lema_pokok, entry.entri, entry.jenis_entri,
            entry.kelas_kata, entry.keterangan_kelas_kata, entry.arti_indonesia,
            entry.arti_batak, entry.jumlah_arti, entry.halaman
        );
    }

    std::cout << "Successfully loaded " << entries.size() << " entries into bidirectional RBTs." << std::endl;

    std::cout << "\nTesting Search ('horas' [Batak -> Indo]):" << std::endl;
    Node* res1 = batakToIndoRbt.search("horas");
    if (!batakToIndoRbt.isNil(res1)) {
        std::cout << "Entri: " << res1->entri << " | Arti: " << res1->arti_indonesia << " | Kelas: " << res1->kelas_kata << std::endl;
    }

    std::cout << "\nTesting Prefix Search ('ba' [Batak prefix]):" << std::endl;
    std::vector<Node*> prefixRes = batakToIndoRbt.prefixSearch("ba");
    for (size_t i = 0; i < std::min((size_t)5, prefixRes.size()); ++i) {
        std::cout << "- " << prefixRes[i]->entri << " (" << prefixRes[i]->arti_indonesia << ")" << std::endl;
    }

    return 0;
}
