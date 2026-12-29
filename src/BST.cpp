#include "BST.h"
#include <iostream>
#include <cstring>

using namespace std;

BSTNode::BSTNode(Book b) {
    data = b;
    left = nullptr;
    right = nullptr;
}

// So sánh chuỗi không phân biệt chữ hoa / thường
static int compareTitleInsensitive(const char* a, const char* b) {
    for (int i = 0; a[i] != '\0' || b[i] != '\0'; i++) {
        char ca = a[i];
        char cb = b[i];
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca + ('a' - 'A'));
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb + ('a' - 'A'));
        if (ca != cb) return (int)(unsigned char)ca - (int)(unsigned char)cb;
    }
    return 0;
}

BSTNode* insertBSTByTitle(BSTNode* root, Book book) {
    if (root == nullptr) return new BSTNode(book);

    int cmp = compareTitleInsensitive(book.title, root->data.title);
    if (cmp == 0) {
        cmp = strcmp(book.isbn, root->data.isbn);
    }

    if (cmp < 0)
        root->left = insertBSTByTitle(root->left, book);
    else if (cmp > 0)
        root->right = insertBSTByTitle(root->right, book);

    return root;
}

void inorderBSTByTitle(BSTNode* root) {
    if (root != nullptr) {
        inorderBSTByTitle(root->left);
        cout << "Ten: " << root->data.title
            << " | ISBN: " << root->data.isbn
            << " | Tac gia: " << root->data.author
            << " | The loai: " << root->data.genre
            << " | Nam XB: " << root->data.year
            << " | So luong: " << root->data.available << "/" << root->data.quantity << "\n";
        inorderBSTByTitle(root->right);
    }
}

static void indexAVLToBST(AVLNode* avlNode, BSTNode*& bstRoot) {
    if (avlNode == nullptr) return;
    bstRoot = insertBSTByTitle(bstRoot, avlNode->data);
    indexAVLToBST(avlNode->left, bstRoot);
    indexAVLToBST(avlNode->right, bstRoot);
}

BSTNode* buildBSTFromAVL(AVLNode* avlRoot) {
    BSTNode* bstRoot = nullptr;
    indexAVLToBST(avlRoot, bstRoot);
    return bstRoot;
}

// Chèn theo ISBN (dùng lặp vòng while để không bị tràn stack khi test N lớn tăng dần)
BSTNode* insertBSTByIsbn(BSTNode* root, Book book) {
    BSTNode* newNode = new BSTNode(book);
    if (root == nullptr) return newNode;

    BSTNode* curr = root;
    BSTNode* parent = nullptr;
    while (curr != nullptr) {
        parent = curr;
        int cmp = strcmp(book.isbn, curr->data.isbn);
        if (cmp < 0) curr = curr->left;
        else if (cmp > 0) curr = curr->right;
        else {
            delete newNode;
            return root;
        }
    }

    if (strcmp(book.isbn, parent->data.isbn) < 0)
        parent->left = newNode;
    else
        parent->right = newNode;

    return root;
}

BSTNode* searchBSTByIsbnWithSteps(BSTNode* root, const char* isbn, int& steps) {
    steps = 0;
    BSTNode* curr = root;
    while (curr != nullptr) {
        steps++;
        int cmp = strcmp(isbn, curr->data.isbn);
        if (cmp == 0) return curr;
        if (cmp < 0) curr = curr->left;
        else curr = curr->right;
    }
    return nullptr;
}

// Giải phóng bằng stack động đơn giản để tránh tràn call stack nếu cây BST bị lệch sâu
void freeBST(BSTNode* root) {
    if (root == nullptr) return;

    int cap = 64;
    int top = 0;
    BSTNode** stack = new BSTNode * [cap];
    stack[top++] = root;

    while (top > 0) {
        BSTNode* curr = stack[--top];
        if (curr->left != nullptr) {
            if (top == cap) {
                int newCap = cap * 2;
                BSTNode** newStack = new BSTNode * [newCap];
                for (int i = 0; i < top; i++) newStack[i] = stack[i];
                delete[] stack;
                stack = newStack;
                cap = newCap;
            }
            stack[top++] = curr->left;
        }
        if (curr->right != nullptr) {
            if (top == cap) {
                int newCap = cap * 2;
                BSTNode** newStack = new BSTNode * [newCap];
                for (int i = 0; i < top; i++) newStack[i] = stack[i];
                delete[] stack;
                stack = newStack;
                cap = newCap;
            }
            stack[top++] = curr->right;
        }
        delete curr;
    }

    delete[] stack;
}