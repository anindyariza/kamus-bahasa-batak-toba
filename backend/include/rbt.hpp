#ifndef RBT_HPP
#define RBT_HPP

#include <string>
#include <vector>

enum Color { RED, BLACK };

struct GimmickData {
    std::string url_foto;
    std::string url_audio;
    std::string deskripsi;
};

struct Node {
    std::string key;              // Search key (Batak word or Indo meaning)
    std::string lema_pokok;       // Lema pokok
    std::string entri;            // Entri asli
    std::string jenis_entri;      // lema_pokok / turunan
    std::string kelas_kata;       // n, v, a, pron, num, adv
    std::string keterangan_kelas_kata; // nomina, verba, dll
    std::string arti_indonesia;   // Arti dalam bahasa Indonesia
    std::vector<std::string> arti_alternatif; // arti_1, arti_2, dll
    int jumlah_arti;
    int halaman;
    GimmickData gimmick;

    Color color;
    Node *parent, *left, *right;

    Node(std::string k, std::string lema, std::string ent, std::string jenis, std::string pos, std::string pos_ket, std::string arti_indo, std::vector<std::string> arti_alt, int jml_arti, int hal)
        : key(k), lema_pokok(lema), entri(ent), jenis_entri(jenis), kelas_kata(pos), keterangan_kelas_kata(pos_ket),
          arti_indonesia(arti_indo), arti_alternatif(arti_alt), jumlah_arti(jml_arti), halaman(hal),
          color(RED), parent(nullptr), left(nullptr), right(nullptr) {}
};

class RedBlackTree {
private:
    Node *root;
    Node *nil;

    void rotateLeft(Node *x);
    void rotateRight(Node *y);
    void fixInsert(Node *k);
    void prefixSearchHelper(Node *node, const std::string& prefix, std::vector<Node*>& results);

public:
    RedBlackTree();
    void insert(Node* node);
    void insert(std::string key, std::string lema, std::string ent, std::string jenis, std::string pos, std::string pos_ket, std::string arti_indo, std::vector<std::string> arti_alt, int jml_arti, int hal);
    Node* search(std::string key);
    std::vector<Node*> prefixSearch(const std::string& prefix);
    bool isNil(Node* node);
    Node* getRoot();
};

#endif
