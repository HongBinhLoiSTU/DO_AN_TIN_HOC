#include "Trie.h"
#include <iostream>
#include <cstring>

using namespace std;

TrieNode::TrieNode() {
    for (int i = 0; i < TRIE_CHAR_SIZE; i++) {
        children[i] = nullptr;
    }
    isEndOfTitle = false;
    booksHead = nullptr;
}

BookTrie::BookTrie() {
    root = new TrieNode();
}

BookTrie::~BookTrie() {
    clearNode(root);
    root = nullptr;
}

// Chuyển ký tự về chỉ số 0..127 (không phân biệt chữ hoa / thường)
int BookTrie::charToIndex(char c) const {
    if (c >= 'A' && c <= 'Z') {
        c = (char)(c + ('a' - 'A'));
    }
    unsigned char uc = (unsigned char)c;
    if (uc >= TRIE_CHAR_SIZE) {
        return TRIE_CHAR_SIZE - 1;
    }
    return (int)uc;
}

void BookTrie::clearNode(TrieNode* node) {
    if (node == nullptr) return;
    for (int i = 0; i < TRIE_CHAR_SIZE; i++) {
        if (node->children[i] != nullptr) {
            clearNode(node->children[i]);
        }
    }
    TrieBookItem* item = node->booksHead;
    while (item != nullptr) {
        TrieBookItem* tmp = item;
        item = item->next;
        delete tmp;
    }
    delete node;
}

void BookTrie::clear() {
    clearNode(root);
    root = new TrieNode();
}

void BookTrie::insert(const char* title, const char* isbn) {
    if (title == nullptr || strlen(title) == 0 || isbn == nullptr) return;

    TrieNode* curr = root;
    for (int i = 0; title[i] != '\0'; i++) {
        int idx = charToIndex(title[i]);
        if (curr->children[idx] == nullptr) {
            curr->children[idx] = new TrieNode();
        }
        curr = curr->children[idx];
    }

    curr->isEndOfTitle = true;

    // Kiểm tra tránh thêm trùng ISBN tại cùng node tên sách
    TrieBookItem* chk = curr->booksHead;
    while (chk != nullptr) {
        if (strcmp(chk->isbn, isbn) == 0) return;
        chk = chk->next;
    }

    TrieBookItem* newItem = new TrieBookItem(isbn);
    newItem->next = curr->booksHead;
    curr->booksHead = newItem;
}

void BookTrie::indexAVL(AVLNode* bookNode) {
    if (bookNode == nullptr) return;
    insert(bookNode->data.title, bookNode->data.isbn);
    indexAVL(bookNode->left);
    indexAVL(bookNode->right);
}

void BookTrie::buildFromAVL(AVLNode* bookRoot) {
    clear();
    indexAVL(bookRoot);
}

bool BookTrie::searchPrefixExists(const char* prefix) const {
    if (prefix == nullptr || strlen(prefix) == 0) return false;
    TrieNode* curr = root;
    for (int i = 0; prefix[i] != '\0'; i++) {
        int idx = charToIndex(prefix[i]);
        if (curr->children[idx] == nullptr) {
            return false;
        }
        curr = curr->children[idx];
    }
    return true;
}

void BookTrie::collectSuggestions(TrieNode* node, AVLNode* bookRoot, int maxResults, int& foundCount) const {
    if (node == nullptr || foundCount >= maxResults) return;

    if (node->isEndOfTitle) {
        TrieBookItem* item = node->booksHead;
        while (item != nullptr && foundCount < maxResults) {
            AVLNode* bNode = searchAVL(bookRoot, item->isbn);
            if (bNode != nullptr) {
                foundCount++;
                cout << foundCount << ". [" << bNode->data.isbn << "] "
                    << bNode->data.title
                    << " | Tac gia: " << bNode->data.author
                    << " | The loai: " << bNode->data.genre
                    << " | Con lai: " << bNode->data.available << "/" << bNode->data.quantity << "\n";
            }
            item = item->next;
        }
    }

    for (int i = 0; i < TRIE_CHAR_SIZE && foundCount < maxResults; i++) {
        if (node->children[i] != nullptr) {
            collectSuggestions(node->children[i], bookRoot, maxResults, foundCount);
        }
    }
}

void BookTrie::autocomplete(const char* prefix, AVLNode* bookRoot, int maxResults) const {
    if (prefix == nullptr) {
        cout << "==> Tu khoa khong hop le!\n";
        return;
    }

    // Bỏ qua khoảng trắng thừa ở đầu từ khóa nhập vào
    int start = 0;
    while (prefix[start] == ' ' || prefix[start] == '\t') start++;

    if (prefix[start] == '\0') {
        cout << "==> Vui long nhap it nhat 1 ky tu bat dau cua ten sach!\n";
        return;
    }

    TrieNode* curr = root;
    for (int i = start; prefix[i] != '\0'; i++) {
        int idx = charToIndex(prefix[i]);
        if (curr->children[idx] == nullptr) {
            cout << "==> Khong tim thay sach nao co ten bat dau bang \"" << (prefix + start) << "\"!\n";
            return;
        }
        curr = curr->children[idx];
    }

    cout << "\n--- GOI Y TEN SACH BAT DAU BANG \"" << (prefix + start) << "\" (TRIE) ---\n";
    int foundCount = 0;
    collectSuggestions(curr, bookRoot, maxResults, foundCount);
    if (foundCount == 0) {
        cout << "(Khong co sach nao khop voi tu khoa nay)\n";
    }
}