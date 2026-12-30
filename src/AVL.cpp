#include "AVL.h"
#include <iostream>
#include <cstring>
#include <algorithm>
#include <cstdlib>

using namespace std;

// Định nghĩa constructor cho AVLNode
AVLNode::AVLNode(Book b) {
    data = b;
    left = nullptr;
    right = nullptr;
    height = 1;
}

int height(AVLNode* N) {
    return N == nullptr ? 0 : N->height;
}

AVLNode* rightRotate(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;

    x->right = y;
    y->left = T2;

    y->height = max(height(y->left), height(y->right)) + 1;
    x->height = max(height(x->left), height(x->right)) + 1;

    return x;
}

AVLNode* leftRotate(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;

    y->left = x;
    x->right = T2;

    x->height = max(height(x->left), height(x->right)) + 1;
    y->height = max(height(y->left), height(y->right)) + 1;

    return y;
}

int getBalance(AVLNode* N) {
    return N == nullptr ? 0 : height(N->left) - height(N->right);
}

AVLNode* insertAVL(AVLNode* node, Book book) {
    if (node == nullptr) return new AVLNode(book);

    if (strcmp(book.isbn, node->data.isbn) < 0)
        node->left = insertAVL(node->left, book);
    else if (strcmp(book.isbn, node->data.isbn) > 0)
        node->right = insertAVL(node->right, book);
    else
        return node; // Không cho phép trùng ISBN

    node->height = 1 + max(height(node->left), height(node->right));
    int balance = getBalance(node);

    // Left Left Case
    if (balance > 1 && strcmp(book.isbn, node->left->data.isbn) < 0)
        return rightRotate(node);

    // Right Right Case
    if (balance < -1 && strcmp(book.isbn, node->right->data.isbn) > 0)
        return leftRotate(node);

    // Left Right Case
    if (balance > 1 && strcmp(book.isbn, node->left->data.isbn) > 0) {
        node->left = leftRotate(node->left);
        return rightRotate(node);
    }

    // Right Left Case
    if (balance < -1 && strcmp(book.isbn, node->right->data.isbn) < 0) {
        node->right = rightRotate(node->right);
        return leftRotate(node);
    }

    return node;
}

AVLNode* searchAVL(AVLNode* root, const char* isbn) {
    if (root == nullptr || strcmp(root->data.isbn, isbn) == 0)
        return root;
    if (strcmp(isbn, root->data.isbn) < 0)
        return searchAVL(root->left, isbn);
    return searchAVL(root->right, isbn);
}

void inorderAVL(AVLNode* root) {
    if (root != nullptr) {
        inorderAVL(root->left);
        cout << "ISBN: " << root->data.isbn
            << " | Ten: " << root->data.title
            << " | Tac gia: " << root->data.author
            << " | The loai: " << root->data.genre
            << " | Nam XB: " << root->data.year
            << " | So luong: " << root->data.available << "/" << root->data.quantity << "\n";
        inorderAVL(root->right);
    }
}

// Tìm node có giá trị nhỏ nhất (dùng cho việc xóa node có 2 con)
AVLNode* minValueNode(AVLNode* node) {
    AVLNode* current = node;
    while (current->left != nullptr)
        current = current->left;
    return current;
}

// Hàm xóa một cuốn sách khỏi cây AVL dựa vào ISBN
AVLNode* deleteAVL(AVLNode* root, const char* isbn) {
    if (root == nullptr) return root;

    int cmp = strcmp(isbn, root->data.isbn);
    if (cmp < 0)
        root->left = deleteAVL(root->left, isbn);
    else if (cmp > 0)
        root->right = deleteAVL(root->right, isbn);
    else {
        if ((root->left == nullptr) || (root->right == nullptr)) {
            AVLNode* temp = root->left ? root->left : root->right;

            if (temp == nullptr) {
                temp = root;
                root = nullptr;
            }
            else
                *root = *temp;
            delete temp;
        }
        else {
            AVLNode* temp = minValueNode(root->right);
            root->data = temp->data;
            root->right = deleteAVL(root->right, temp->data.isbn);
        }
    }

    if (root == nullptr) return root;

    root->height = 1 + max(height(root->left), height(root->right));
    int balance = getBalance(root);

    if (balance > 1 && getBalance(root->left) >= 0)
        return rightRotate(root);

    if (balance > 1 && getBalance(root->left) < 0) {
        root->left = leftRotate(root->left);
        return rightRotate(root);
    }

    if (balance < -1 && getBalance(root->right) <= 0)
        return leftRotate(root);

    if (balance < -1 && getBalance(root->right) > 0) {
        root->right = rightRotate(root->right);
        return leftRotate(root);
    }

    return root;
}

void freeAVL(AVLNode* root) {
    if (root == nullptr) return;
    freeAVL(root->left);
    freeAVL(root->right);
    delete root;
}

// Lưu cây AVL xuống file nhị phân (Duyệt tiền thứ tự Pre-order)
void saveAVLToFile(AVLNode* root, std::ofstream& outFile) {
    if (root == nullptr) return;
    outFile.write(reinterpret_cast<char*>(&(root->data)), sizeof(Book));
    saveAVLToFile(root->left, outFile);
    saveAVLToFile(root->right, outFile);
}

// Đọc cây AVL từ file nhị phân khi khởi động
AVLNode* loadAVLFromFile(const std::string& filename, AVLNode* root) {
    std::ifstream inFile(filename, std::ios::binary);
    if (!inFile) return root;
    Book b;
    while (inFile.read(reinterpret_cast<char*>(&b), sizeof(Book))) {
        root = insertAVL(root, b);
    }
    inFile.close();
    return root;
}

AVLNode* findBookNode(AVLNode* root, const char* isbn) {
    if (root == nullptr) return nullptr;

    int cmp = strcmp(isbn, root->data.isbn);
    if (cmp == 0) return root;
    if (cmp < 0) return findBookNode(root->left, isbn);
    return findBookNode(root->right, isbn);
}

// Hàm đọc chuỗi an toàn tránh tràn bộ đệm khi nhập quá dài
static void docChuoiAVL(char s[], int maxLen) {
    cin.getline(s, maxLen);
    if (cin.fail() && !cin.eof()) {
        cin.clear();
        cin.ignore(1000, '\n');
    }
}

bool editBookAVL(AVLNode*& root, const char* targetIsbn, char outNewIsbn[16]) {
    outNewIsbn[0] = '\0';
    AVLNode* target = findBookNode(root, targetIsbn);
    if (target == nullptr) {
        cout << "==> Khong tim thay sach co ISBN: " << targetIsbn << "\n";
        return false;
    }

    Book updated = target->data;
    int subChoice = 0;

    cout << "\n--- SUA THONG TIN SACH (ISBN: " << target->data.isbn << ") ---\n";
    cout << "1. Sua ma ISBN\n";
    cout << "2. Sua ten sach\n";
    cout << "3. Sua tac gia\n";
    cout << "4. Sua the loai\n";
    cout << "5. Sua nam xuat ban\n";
    cout << "6. Sua tong so luong\n";
    cout << "0. Huy bo\n";
    cout << "Nhap lua chon: ";
    cin >> subChoice;
    if (cin.fail()) {
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "==> Lua chon khong hop le!\n";
        return false;
    }
    cin.ignore(1000, '\n');

    switch (subChoice) {
    case 1: {
        char newIsbn[16];
        cout << "Nhap ma ISBN moi: ";
        docChuoiAVL(newIsbn, sizeof(newIsbn));

        if (strlen(newIsbn) == 0) {
            cout << "==> Ma ISBN khong duoc de trong!\n";
            return false;
        }
        if (strcmp(newIsbn, target->data.isbn) != 0 && findBookNode(root, newIsbn) != nullptr) {
            cout << "==> Ma ISBN moi da ton tai tren cay AVL!\n";
            return false;
        }

        strcpy_s(updated.isbn, sizeof(updated.isbn), newIsbn);
        root = deleteAVL(root, targetIsbn);
        root = insertAVL(root, updated);
        strcpy_s(outNewIsbn, 16, newIsbn);
        cout << "==> Da cap nhat ISBN va can bang lai cay AVL thanh cong!\n";
        return strcmp(targetIsbn, newIsbn) != 0;
    }
    case 2: {
        char buf[96];
        cout << "Nhap ten sach moi: ";
        docChuoiAVL(buf, sizeof(buf));
        if (strlen(buf) > 0) {
            strcpy_s(updated.title, sizeof(updated.title), buf);
            target->data = updated;
            cout << "==> Da cap nhat ten sach thanh cong!\n";
        }
        else {
            cout << "==> Ten sach khong duoc de trong!\n";
        }
        break;
    }
    case 3: {
        char buf[64];
        cout << "Nhap tac gia moi: ";
        docChuoiAVL(buf, sizeof(buf));
        if (strlen(buf) > 0) {
            strcpy_s(updated.author, sizeof(updated.author), buf);
            target->data = updated;
            cout << "==> Da cap nhat tac gia thanh cong!\n";
        }
        else {
            cout << "==> Tac gia khong duoc de trong!\n";
        }
        break;
    }
    case 4: {
        char buf[32];
        cout << "Nhap the loai moi: ";
        docChuoiAVL(buf, sizeof(buf));
        if (strlen(buf) > 0) {
            strcpy_s(updated.genre, sizeof(updated.genre), buf);
            target->data = updated;
            cout << "==> Da cap nhat the loai thanh cong!\n";
        }
        else {
            cout << "==> The loai khong duoc de trong!\n";
        }
        break;
    }
    case 5: {
        int newYear = 0;
        cout << "Nhap nam xuat ban moi: ";
        cin >> newYear;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "==> Nam xuat ban khong hop le!\n";
            break;
        }
        cin.ignore(1000, '\n');
        if (newYear > 0) {
            updated.year = newYear;
            target->data = updated;
            cout << "==> Da cap nhat nam xuat ban thanh cong!\n";
        }
        else {
            cout << "==> Nam xuat ban khong hop le!\n";
        }
        break;
    }
    case 6: {
        int newQty = 0;
        int borrowed = updated.quantity - updated.available;
        cout << "Nhap tong so luong moi (>= " << borrowed << " dang duoc muon): ";
        cin >> newQty;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "==> So luong khong hop le!\n";
            break;
        }
        cin.ignore(1000, '\n');
        if (newQty >= borrowed && newQty >= 0) {
            updated.quantity = newQty;
            updated.available = newQty - borrowed;
            target->data = updated;
            cout << "==> Da cap nhat so luong thanh cong!\n";
        }
        else {
            cout << "==> So luong khong hop le!\n";
        }
        break;
    }
    case 0:
        cout << "==> Da huy thao tac sua sach.\n";
        break;
    default:
        cout << "==> Lua chon khong hop le!\n";
        break;
    }

    return false;
}

static void exportInOrderText(AVLNode* root, std::ofstream& fout) {
    if (root == nullptr) return;
    exportInOrderText(root->left, fout);
    fout << root->data.isbn << "|"
        << root->data.title << "|"
        << root->data.author << "|"
        << root->data.genre << "|"
        << root->data.year << "|"
        << root->data.quantity << "|"
        << root->data.available << "\n";
    exportInOrderText(root->right, fout);
}

bool exportBooksToText(AVLNode* root, const char* filename) {
    std::ofstream fout(filename, std::ios::out);
    if (!fout.is_open()) return false;
    fout << "#ISBN|TenSach|TacGia|TheLoai|NamXB|TongSoLuong|ConLai\n";
    exportInOrderText(root, fout);
    fout.close();
    return true;
}

int importBooksFromText(AVLNode*& root, const char* filename) {
    std::ifstream fin(filename);
    if (!fin.is_open()) return -1;

    char line[512];
    int importedCount = 0;

    while (fin.getline(line, sizeof(line))) {
        int len = (int)strlen(line);
        while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == ' ' || line[len - 1] == '\t')) {
            line[--len] = '\0';
        }
        if (len == 0 || line[0] == '#') continue;

        char fields[7][128];
        int fIdx = 0;
        int cIdx = 0;
        for (int i = 0; i <= len && fIdx < 7; i++) {
            if (line[i] == '|' || line[i] == '\0') {
                fields[fIdx][cIdx] = '\0';
                fIdx++;
                cIdx = 0;
            }
            else if (cIdx < 127) {
                fields[fIdx][cIdx++] = line[i];
            }
        }

        if (fIdx < 6) continue;
        if (strlen(fields[0]) == 0 || searchAVL(root, fields[0]) != nullptr) continue;

        int year = atoi(fields[4]);
        int qty = atoi(fields[5]);
        int avail = (fIdx >= 7) ? atoi(fields[6]) : qty;
        if (year <= 0 || qty <= 0) continue;
        if (avail < 0 || avail > qty) avail = qty;

        Book b;
        strcpy_s(b.isbn, sizeof(b.isbn), fields[0]);
        strcpy_s(b.title, sizeof(b.title), fields[1]);
        strcpy_s(b.author, sizeof(b.author), fields[2]);
        strcpy_s(b.genre, sizeof(b.genre), fields[3]);
        b.year = year;
        b.quantity = qty;
        b.available = avail;

        root = insertAVL(root, b);
        importedCount++;
    }

    fin.close();
    return importedCount;
}