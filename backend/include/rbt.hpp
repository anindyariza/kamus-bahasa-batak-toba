#ifndef RBT_HPP
#define RBT_HPP

#include <cstddef>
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
    std::vector<std::size_t> payloads; // Indices into Dictionary entries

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
    std::size_t size_;

    void rotateLeft(Node *x);
    void rotateRight(Node *y);
    void fixInsert(Node *k);
    void transplant(Node *u, Node *v);
    Node* minimum(Node *node) const;
    void fixDelete(Node *x);
    void prefixSearchHelper(Node *node, const std::string& prefix, std::vector<Node*>& results, std::size_t limit) const;
    void destroy(Node *node);
    Node* cloneSubtree(Node *node, Node *parent, const RedBlackTree& source);

public:
    RedBlackTree();
    ~RedBlackTree();
    RedBlackTree(const RedBlackTree& other);
    RedBlackTree& operator=(const RedBlackTree& other);
    RedBlackTree(RedBlackTree&& other) noexcept;
    RedBlackTree& operator=(RedBlackTree&& other) noexcept;
    void swap(RedBlackTree& other) noexcept;
    void clear();
    std::size_t size() const;
    bool empty() const { return size_ == 0; }
    bool validate() const;
    Node* insert(std::string key, std::string translation, std::string pos = "");
    bool remove(const std::string& key);
    Node* search(std::string key) const;
    std::vector<Node*> prefixSearch(const std::string& prefix, std::size_t limit = static_cast<std::size_t>(-1)) const;
    bool isNil(Node* node) const;
    Node* getRoot();
};

#endif
