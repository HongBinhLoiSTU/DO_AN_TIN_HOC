#pragma once
#include "ThuVien.h"
#include "AVL.h"

struct BSTNode {
    Book data;
    BSTNode* left;
    BSTNode* right;

    BSTNode(Book b);
};

// Cây BST sắp xếp theo Tên sách (dùng in danh mục theo tên A -> Z)
BSTNode* insertBSTByTitle(BSTNode* root, Book book);
void inorderBSTByTitle(BSTNode* root);
BSTNode* buildBSTFromAVL(AVLNode* avlRoot);

// Cây BST sắp xếp theo ISBN (dùng cho bài đo hiệu năng AVL vs BST)
BSTNode* insertBSTByIsbn(BSTNode* root, Book book);
BSTNode* searchBSTByIsbnWithSteps(BSTNode* root, const char* isbn, int& steps);

// Giải phóng bộ nhớ cây BST
void freeBST(BSTNode* root);