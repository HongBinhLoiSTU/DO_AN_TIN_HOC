#pragma once
#include "ThuVien.h"
#include <fstream>

struct AVLNode {
    Book data;
    AVLNode* left;
    AVLNode* right;
    int height;

    AVLNode(Book b); // Khai báo constructor
};

// Khai báo nguyên mẫu các hàm
int height(AVLNode* N);
AVLNode* rightRotate(AVLNode* y);
AVLNode* leftRotate(AVLNode* x);
int getBalance(AVLNode* N);
AVLNode* insertAVL(AVLNode* node, Book book);
AVLNode* searchAVL(AVLNode* root, const char* isbn);
void inorderAVL(AVLNode* root);
AVLNode* minValueNode(AVLNode* node);
AVLNode* deleteAVL(AVLNode* root, const char* isbn);
void freeAVL(AVLNode* root);

// Tìm node sách theo ISBN (trả về nullptr nếu không tồn tại)
AVLNode* findBookNode(AVLNode* root, const char* isbn);

// Sửa thông tin sách theo ISBN (trả về true nếu có đổi ISBN để đồng bộ)
bool editBookAVL(AVLNode*& root, const char* targetIsbn, char outNewIsbn[16]);

// Nguyên mẫu hàm file I/O nhị phân
void saveAVLToFile(AVLNode* root, std::ofstream& outFile);
AVLNode* loadAVLFromFile(const std::string& filename, AVLNode* root);

// Import / Export danh mục sách ra file văn bản (.txt)
bool exportBooksToText(AVLNode* root, const char* filename);
int importBooksFromText(AVLNode*& root, const char* filename);