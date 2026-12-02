#include "../include/rbt.hpp"
#include "../include/csv_parser.hpp"
#include <iostream>
#include <algorithm>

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
        std::string translation = entry.arti_indonesia;
        if (!entry.arti_batak.empty()) {
            translation = entry.arti_batak[0];
        }
        
        // Batak -> Indo
        batakToIndoRbt.insert(entry.entri, translation, entry.kelas_kata);
        
        // Indo -> Batak
        indToBatakRbt.insert(translation, entry.entri, entry.kelas_kata);
    }

    std::cout << "Successfully loaded " << entries.size() << " entries into RBTs." << std::endl;

    std::cout << "\nTesting Search ('horas' -> Indo):" << std::endl;
    Node* res1 = batakToIndoRbt.search("horas");
    if (!batakToIndoRbt.isNil(res1)) {
        std::cout << "Found: " << res1->key << " -> " << res1->translation << std::endl;
    }

    std::cout << "\nTesting Search ('air' -> Batak):" << std::endl;
    Node* res2 = indToBatakRbt.search("air");
    if (!indToBatakRbt.isNil(res2)) {
        std::cout << "Found: " << res2->key << " -> " << res2->translation << std::endl;
    }

    return 0;
}
