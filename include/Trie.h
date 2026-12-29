#pragma once
#include "ThuVien.h"
#include "AVL.h"
#include <cstring>

const int TRIE_CHAR_SIZE = 128; // Bảng mã ASCII chuẩn

// Danh sách các mã ISBN có cùng tên sách tại node kết thúc từ
struct TrieBookItem {
    char isbn[16];
    TrieBookItem* next;

    TrieBookItem(const char* id) : next(nullptr) {
        strcpy_s(isbn, sizeof(isbn), id);
    }
};

struct TrieNode {
    TrieNode* children[TRIE_CHAR_SIZE];
    bool isEndOfTitle;
    TrieBookItem* booksHead;

    TrieNode();
};

class BookTrie {
private:
    TrieNode* root;

    int charToIndex(char c) const;
    void clearNode(TrieNode* node);
    void indexAVL(AVLNode* bookNode);
    void collectSuggestions(TrieNode* node, AVLNode* bookRoot, int maxResults, int& foundCount) const;

public:
    BookTrie();
    ~BookTrie();

    void clear();
    void insert(const char* title, const char* isbn);
    void buildFromAVL(AVLNode* bookRoot);
    bool searchPrefixExists(const char* prefix) const;
    void autocomplete(const char* prefix, AVLNode* bookRoot, int maxResults = 10) const;
};