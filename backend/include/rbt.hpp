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
    std::string key;              // Primary key (search term)
    std::string translation;      // Target translation
    std::string part_of_speech;   // Kelas kata (n, v, adj, dll)
    std::vector<std::string> examples; // Contoh kalimat
    GimmickData gimmick;          // Metadata easter egg

    Color color;
    Node *parent, *left, *right;

    Node(std::string k, std::string t, std::string pos = "")
        : key(k), translation(t), part_of_speech(pos), color(RED),
          parent(nullptr), left(nullptr), right(nullptr) {}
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
    void insert(std::string key, std::string translation, std::string pos = "");
    Node* search(std::string key);
    std::vector<Node*> prefixSearch(const std::string& prefix);
    bool isNil(Node* node);
    Node* getRoot();
};

#endif
