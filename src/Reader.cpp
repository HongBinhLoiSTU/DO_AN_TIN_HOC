#include "Reader.h"
#include <iostream>
#include <cstring>
#include <ctime>

using namespace std;

ReaderNode::ReaderNode(Reader r) {
    data = r;
    next = nullptr;
}

ReaderHashTable::ReaderHashTable() {
    for (int i = 0; i < TABLE_SIZE; i++) {
        buckets[i] = nullptr;
    }
}

ReaderHashTable::~ReaderHashTable() {
    for (int i = 0; i < TABLE_SIZE; i++) {
        ReaderNode* current = buckets[i];
        while (current != nullptr) {
            ReaderNode* temp = current;
            current = current->next;
            delete temp;
        }
    }
}

// Hàm băm tính tổng mã ASCII của chuỗi CMND/CCCD
int ReaderHashTable::hashFunction(const char* cmnd) {
    unsigned int sum = 0;
    for (int i = 0; cmnd[i] != '\0'; i++) {
        sum += (unsigned char)cmnd[i];
    }
    return sum % TABLE_SIZE;
}

// Thêm độc giả vào bảng băm (Xử lý va chạm bằng Separate Chaining)
bool ReaderHashTable::insertReader(Reader r) {
    int index = hashFunction(r.cmnd);

    ReaderNode* current = buckets[index];
    while (current != nullptr) {
        if (strcmp(current->data.cmnd, r.cmnd) == 0) {
            return false; // Đã tồn tại
        }
        current = current->next;
    }

    ReaderNode* newNode = new ReaderNode(r);
    newNode->next = buckets[index];
    buckets[index] = newNode;
    return true;
}

bool ReaderHashTable::deleteReader(const char* cmnd) {
    int index = hashFunction(cmnd);
    ReaderNode* current = buckets[index];
    ReaderNode* prev = nullptr;

    while (current != nullptr) {
        if (strcmp(current->data.cmnd, cmnd) == 0) {
            if (prev == nullptr) {
                buckets[index] = current->next;
            }
            else {
                prev->next = current->next;
            }
            delete current;
            return true;
        }
        prev = current;
        current = current->next;
    }
    return false;
}

static void docChuoiReader(char s[], int maxLen) {
    cin.getline(s, maxLen);
    if (cin.fail() && !cin.eof()) {
        cin.clear();
        cin.ignore(1000, '\n');
    }
}

bool ReaderHashTable::editReader(const char* cmnd) {
    ReaderNode* target = searchReader(cmnd);
    if (target == nullptr) {
        cout << "==> Khong tim thay doc gia co CCCD: " << cmnd << "\n";
        return false;
    }

    int subChoice = 0;
    cout << "\n--- SUA THONG TIN DOC GIA (CCCD: " << target->data.cmnd << ") ---\n";
    cout << "1. Sua ho va ten\n";
    cout << "2. Sua email\n";
    cout << "3. Sua so dien thoai\n";
    cout << "4. Sua loai the (0: SV, 1: GV)\n";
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
        char buf[64];
        cout << "Nhap ho va ten moi: ";
        docChuoiReader(buf, sizeof(buf));
        if (strlen(buf) > 0) {
            strcpy_s(target->data.name, sizeof(target->data.name), buf);
            cout << "==> Da cap nhat ho ten thanh cong!\n";
            return true;
        }
        cout << "==> Ho ten khong duoc de trong!\n";
        return false;
    }
    case 2: {
        char buf[64];
        cout << "Nhap email moi: ";
        docChuoiReader(buf, sizeof(buf));
        if (strlen(buf) > 0) {
            strcpy_s(target->data.email, sizeof(target->data.email), buf);
            cout << "==> Da cap nhat email thanh cong!\n";
            return true;
        }
        cout << "==> Email khong duoc de trong!\n";
        return false;
    }
    case 3: {
        char buf[16];
        cout << "Nhap so dien thoai moi: ";
        docChuoiReader(buf, sizeof(buf));
        if (strlen(buf) > 0) {
            strcpy_s(target->data.phone, sizeof(target->data.phone), buf);
            cout << "==> Da cap nhat SDT thanh cong!\n";
            return true;
        }
        cout << "==> SDT khong duoc de trong!\n";
        return false;
    }
    case 4: {
        int newType = -1;
        cout << "Nhap loai the moi (0: SV, 1: GV): ";
        cin >> newType;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "==> Loai the khong hop le!\n";
            return false;
        }
        cin.ignore(1000, '\n');
        if (newType == 0 || newType == 1) {
            target->data.cardType = newType;
            cout << "==> Da cap nhat loai the thanh cong!\n";
            return true;
        }
        cout << "==> Loai the chi chon 0 (SV) hoac 1 (GV)!\n";
        return false;
    }
    case 0:
        cout << "==> Da huy thao tac sua doc gia.\n";
        return false;
    default:
        cout << "==> Lua chon khong hop le!\n";
        return false;
    }
}

// Tìm kiếm độc giả theo số CCCD/CMND
ReaderNode* ReaderHashTable::searchReader(const char* cmnd) {
    int index = hashFunction(cmnd);
    ReaderNode* current = buckets[index];
    while (current != nullptr) {
        if (strcmp(current->data.cmnd, cmnd) == 0) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

// In toàn bộ danh sách độc giả trong bảng băm
void ReaderHashTable::printTable() {
    bool isEmpty = true;
    for (int i = 0; i < TABLE_SIZE; i++) {
        ReaderNode* current = buckets[i];
        while (current != nullptr) {
            isEmpty = false;
            cout << "CCCD: " << current->data.cmnd
                << " | Ho ten: " << current->data.name
                << " | Email: " << current->data.email
                << " | SDT: " << current->data.phone
                << " | Loai the: " << (current->data.cardType == 0 ? "SV" : "GV") << "\n";
            current = current->next;
        }
    }
    if (isEmpty) {
        cout << "(Bang bam doc gia dang trong)\n";
    }
}

void ReaderHashTable::printStatsByCardType() {
    int svCount = 0;
    int gvCount = 0;
    int otherCount = 0;
    for (int i = 0; i < TABLE_SIZE; i++) {
        ReaderNode* current = buckets[i];
        while (current != nullptr) {
            if (current->data.cardType == 0) svCount++;
            else if (current->data.cardType == 1) gvCount++;
            else otherCount++;
            current = current->next;
        }
    }
    int total = svCount + gvCount + otherCount;
    cout << "\n--- THONG KE DOC GIA THEO LOAI THE ---\n";
    cout << "Tong so doc gia      : " << total << "\n";
    cout << "The Sinh vien (0)    : " << svCount << "\n";
    cout << "The Giang vien (1)   : " << gvCount << "\n";
    if (otherCount > 0) {
        cout << "Loai khac            : " << otherCount << "\n";
    }
}

// 1. Tìm kiếm tuần tự trên toàn bộ bảng băm
ReaderNode* ReaderHashTable::sequentialSearch(const char* cmnd, int& steps) {
    steps = 0;
    for (int i = 0; i < TABLE_SIZE; i++) {
        ReaderNode* current = buckets[i];
        while (current != nullptr) {
            steps++;
            if (strcmp(current->data.cmnd, cmnd) == 0) {
                return current;
            }
            current = current->next;
        }
    }
    return nullptr;
}

// 2. Tìm kiếm bằng Hash Table (vào thẳng bucket) kèm đếm số bước
ReaderNode* ReaderHashTable::hashSearchWithSteps(const char* cmnd, int& steps) {
    steps = 0;
    int index = hashFunction(cmnd);
    ReaderNode* current = buckets[index];
    while (current != nullptr) {
        steps++;
        if (strcmp(current->data.cmnd, cmnd) == 0) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

// 3. Hàm so sánh hiệu năng trực quan in ra màn hình
void ReaderHashTable::compareSearch(const char* cmnd) {
    int seqSteps = 0, hashSteps = 0;

    clock_t startSeq = clock();
    ReaderNode* foundSeq = sequentialSearch(cmnd, seqSteps);
    clock_t endSeq = clock();
    double timeSeq = (double)(endSeq - startSeq) / CLOCKS_PER_SEC * 1000;

    clock_t startHash = clock();
    ReaderNode* foundHash = hashSearchWithSteps(cmnd, hashSteps);
    clock_t endHash = clock();
    double timeHash = (double)(endHash - startHash) / CLOCKS_PER_SEC * 1000;

    cout << "\n========================================\n";
    cout << "    SO SANH HIEU NANG TIM KIEM DOC GIA    \n";
    cout << "========================================\n";
    if (foundSeq != nullptr && foundHash != nullptr) {
        cout << "-> Tim thay doc gia: " << foundHash->data.name << "\n";
    }
    else {
        cout << "-> Khong tim thay doc gia co CCCD: " << cmnd << "\n";
    }
    cout << "----------------------------------------\n";
    cout << "1. Tim kiem tuan tu (Sequential Search):\n";
    cout << "   - So phep so sanh (steps): " << seqSteps << "\n";
    cout << "   - Thoi gian xu ly: " << timeSeq << " ms\n\n";
    cout << "2. Tim kiem bang Bang bam (Hash Table):\n";
    cout << "   - So phep so sanh (steps): " << hashSteps << "\n";
    cout << "   - Thoi gian xu ly: " << timeHash << " ms\n";
    cout << "========================================\n";
}

void ReaderHashTable::saveToFile(const std::string& filename) {
    std::ofstream outFile(filename, std::ios::binary);
    if (!outFile) return;
    for (int i = 0; i < TABLE_SIZE; i++) {
        ReaderNode* current = buckets[i];
        while (current != nullptr) {
            outFile.write(reinterpret_cast<char*>(&(current->data)), sizeof(Reader));
            current = current->next;
        }
    }
    outFile.close();
}

void ReaderHashTable::loadFromFile(const std::string& filename) {
    std::ifstream inFile(filename, std::ios::binary);
    if (!inFile) return;
    Reader r;
    while (inFile.read(reinterpret_cast<char*>(&r), sizeof(Reader))) {
        insertReader(r);
    }
    inFile.close();
}