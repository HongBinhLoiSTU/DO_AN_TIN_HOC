#include "Graph.h"
#include <iostream>
#include <queue>
#include <cstring>

using namespace std;

static bool hasVisited(char visited[][16], int count, const char* isbn) {
    for (int i = 0; i < count; i++) {
        if (strcmp(visited[i], isbn) == 0) return true;
    }
    return false;
}

static int compareGenreInsensitive(const char* a, const char* b) {
    int startA = 0, endA = (int)strlen(a);
    while (startA < endA && (a[startA] == ' ' || a[startA] == '\t')) startA++;
    while (endA > startA && (a[endA - 1] == ' ' || a[endA - 1] == '\t')) endA--;

    int startB = 0, endB = (int)strlen(b);
    while (startB < endB && (b[startB] == ' ' || b[startB] == '\t')) startB++;
    while (endB > startB && (b[endB - 1] == ' ' || b[endB - 1] == '\t')) endB--;

    int lenA = endA - startA;
    int lenB = endB - startB;
    if (lenA == 0 || lenB == 0) return -1; // Không nối cạnh nếu thể loại trống

    int minLen = lenA < lenB ? lenA : lenB;
    for (int i = 0; i < minLen; i++) {
        char ca = a[startA + i];
        char cb = b[startB + i];
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca + ('a' - 'A'));
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb + ('a' - 'A'));
        if (ca != cb) return (int)ca - (int)cb;
    }
    return lenA - lenB;
}

BookGraph::BookGraph() : head(nullptr) {}

BookGraph::~BookGraph() {
    clear();
}

void BookGraph::clear() {
    GraphVertex* v = head;
    while (v != nullptr) {
        GraphAdjNode* e = v->adjHead;
        while (e != nullptr) {
            GraphAdjNode* tmpE = e;
            e = e->next;
            delete tmpE;
        }
        GraphVertex* tmpV = v;
        v = v->next;
        delete tmpV;
    }
    head = nullptr;
}

GraphVertex* BookGraph::findVertex(const char* isbn) const {
    GraphVertex* curr = head;
    while (curr != nullptr) {
        if (strcmp(curr->isbn, isbn) == 0) return curr;
        curr = curr->next;
    }
    return nullptr;
}

void BookGraph::addUndirectedEdge(const char* uIsbn, const char* vIsbn) {
    if (strcmp(uIsbn, vIsbn) == 0) return;
    GraphVertex* vu = findVertex(uIsbn);
    GraphVertex* vv = findVertex(vIsbn);
    if (!vu || !vv) return;

    GraphAdjNode* chk = vu->adjHead;
    while (chk != nullptr) {
        if (strcmp(chk->isbn, vIsbn) == 0) return;
        chk = chk->next;
    }

    GraphAdjNode* n1 = new GraphAdjNode(vIsbn);
    n1->next = vu->adjHead;
    vu->adjHead = n1;

    GraphAdjNode* n2 = new GraphAdjNode(uIsbn);
    n2->next = vv->adjHead;
    vv->adjHead = n2;
}

void BookGraph::indexAVLNodes(AVLNode* root) {
    if (root == nullptr) return;
    if (findVertex(root->data.isbn) == nullptr) {
        GraphVertex* nv = new GraphVertex(root->data.isbn, root->data.genre);
        nv->next = head;
        head = nv;
    }
    indexAVLNodes(root->left);
    indexAVLNodes(root->right);
}

void BookGraph::linkSameGenre(AVLNode* root) {
    if (root == nullptr) return;
    GraphVertex* curr = head;
    while (curr != nullptr) {
        if (strcmp(curr->isbn, root->data.isbn) != 0 &&
            compareGenreInsensitive(curr->genre, root->data.genre) == 0) {
            addUndirectedEdge(root->data.isbn, curr->isbn);
        }
        curr = curr->next;
    }
    linkSameGenre(root->left);
    linkSameGenre(root->right);
}

void BookGraph::buildFromAVL(AVLNode* bookRoot) {
    clear();
    indexAVLNodes(bookRoot);
    linkSameGenre(bookRoot);
}

void BookGraph::suggestByBFS(const char* startIsbn, AVLNode* bookRoot, int maxSuggest) const {
    GraphVertex* start = findVertex(startIsbn);
    if (!start) {
        cout << "==> Khong tim thay sach co ISBN '" << startIsbn << "' trong do thi!\n";
        return;
    }

    int vertexCount = 0;
    for (GraphVertex* p = head; p != nullptr; p = p->next) vertexCount++;
    if (vertexCount <= 0) vertexCount = 1;

    char (*visited)[16] = new char[vertexCount][16];
    int visitedCount = 0;
    queue<const GraphVertex*> q;

    strcpy_s(visited[visitedCount++], sizeof(visited[0]), start->isbn);
    q.push(start);

    cout << "\n--- GOI Y SACH CUNG THE LOAI (" << start->genre << ") [BFS] ---\n";
    int shown = 0;

    while (!q.empty() && shown < maxSuggest) {
        const GraphVertex* u = q.front();
        q.pop();

        GraphAdjNode* adj = u->adjHead;
        while (adj != nullptr && shown < maxSuggest) {
            if (!hasVisited(visited, visitedCount, adj->isbn) && visitedCount < vertexCount) {
                strcpy_s(visited[visitedCount++], sizeof(visited[0]), adj->isbn);
                GraphVertex* v = findVertex(adj->isbn);
                if (v) {
                    q.push(v);
                    if (strcmp(v->isbn, startIsbn) != 0) {
                        AVLNode* bNode = searchAVL(bookRoot, v->isbn);
                        if (bNode) {
                            cout << (shown + 1) << ". [" << bNode->data.isbn << "] "
                                << bNode->data.title << " | Tac gia: " << bNode->data.author
                                << " | Con lai: " << bNode->data.available << "\n";
                            shown++;
                        }
                    }
                }
            }
            adj = adj->next;
        }
    }

    if (shown == 0) {
        cout << "(Khong co sach nao khac cung the loai de goi y)\n";
    }
    delete[] visited;
}

void BookGraph::dfsHelper(const char* currIsbn, const char* startIsbn, AVLNode* bookRoot,
    char visited[][16], int& visitedCount, int maxVisited, int maxSuggest, int& shownCount) const {
    if (shownCount >= maxSuggest || visitedCount >= maxVisited) return;
    strcpy_s(visited[visitedCount++], sizeof(visited[0]), currIsbn);

    if (strcmp(currIsbn, startIsbn) != 0) {
        AVLNode* bNode = searchAVL(bookRoot, currIsbn);
        if (bNode) {
            cout << (shownCount + 1) << ". [" << bNode->data.isbn << "] "
                << bNode->data.title << " | Tac gia: " << bNode->data.author
                << " | Con lai: " << bNode->data.available << "\n";
            shownCount++;
        }
    }

    GraphVertex* u = findVertex(currIsbn);
    if (!u) return;

    GraphAdjNode* adj = u->adjHead;
    while (adj != nullptr && shownCount < maxSuggest) {
        if (!hasVisited(visited, visitedCount, adj->isbn)) {
            dfsHelper(adj->isbn, startIsbn, bookRoot, visited, visitedCount, maxVisited, maxSuggest, shownCount);
        }
        adj = adj->next;
    }
}

void BookGraph::suggestByDFS(const char* startIsbn, AVLNode* bookRoot, int maxSuggest) const {
    GraphVertex* start = findVertex(startIsbn);
    if (!start) {
        cout << "==> Khong tim thay sach co ISBN '" << startIsbn << "' trong do thi!\n";
        return;
    }

    int vertexCount = 0;
    for (GraphVertex* p = head; p != nullptr; p = p->next) vertexCount++;
    if (vertexCount <= 0) vertexCount = 1;

    char (*visited)[16] = new char[vertexCount][16];
    int visitedCount = 0;
    int shown = 0;

    cout << "\n--- GOI Y SACH CUNG THE LOAI (" << start->genre << ") [DFS] ---\n";
    dfsHelper(startIsbn, startIsbn, bookRoot, visited, visitedCount, vertexCount, maxSuggest, shown);
    if (shown == 0) {
        cout << "(Khong co sach nao khac cung the loai de goi y)\n";
    }
    delete[] visited;
}