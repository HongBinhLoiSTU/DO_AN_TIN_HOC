#pragma once
#include "ThuVien.h"
#include "AVL.h"
#include <cstring>

struct GraphAdjNode {
    char isbn[16];
    GraphAdjNode* next;

    GraphAdjNode(const char* id) : next(nullptr) {
        strcpy_s(isbn, sizeof(isbn), id);
    }
};

struct GraphVertex {
    char isbn[16];
    char genre[32];
    GraphAdjNode* adjHead;
    GraphVertex* next;

    GraphVertex(const char* id, const char* g) : adjHead(nullptr), next(nullptr) {
        strcpy_s(isbn, sizeof(isbn), id);
        strcpy_s(genre, sizeof(genre), g);
    }
};

class BookGraph {
private:
    GraphVertex* head;

    GraphVertex* findVertex(const char* isbn) const;
    void addUndirectedEdge(const char* uIsbn, const char* vIsbn);
    void indexAVLNodes(AVLNode* root);
    void linkSameGenre(AVLNode* root);
    void dfsHelper(const char* currIsbn, const char* startIsbn, AVLNode* bookRoot,
        char visited[][16], int& visitedCount, int maxVisited, int maxSuggest, int& shownCount) const;

public:
    BookGraph();
    ~BookGraph();

    void clear();
    void buildFromAVL(AVLNode* bookRoot);
    void suggestByBFS(const char* startIsbn, AVLNode* bookRoot, int maxSuggest = 5) const;
    void suggestByDFS(const char* startIsbn, AVLNode* bookRoot, int maxSuggest = 5) const;
};