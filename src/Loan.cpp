#include "Loan.h"
#include <iostream>
#include <cstring>
#include <cstdio>

using namespace std;

static bool isLeapYear(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static int daysInMonth(int y, int m) {
    int days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m == 2 && isLeapYear(y)) return 29;
    return days[m - 1];
}

static int dateToDays(const char* yyyymmdd) {
    if (yyyymmdd == nullptr || strlen(yyyymmdd) != 10) return -1;
    if (yyyymmdd[4] != '-' || yyyymmdd[7] != '-') return -1;

    int y = 0, m = 0, d = 0;
    if (sscanf_s(yyyymmdd, "%d-%d-%d", &y, &m, &d) != 3) return -1;
    if (y < 1900 || y > 2100 || m < 1 || m > 12) return -1;
    if (d < 1 || d > daysInMonth(y, m)) return -1;

    if (m <= 2) {
        y -= 1;
        m += 12;
    }
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153 * (unsigned)m + (m > 2 ? -457 : 455)) / 5 + (unsigned)d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (int)doe;
}

bool isValidDate(const char* yyyymmdd) {
    return dateToDays(yyyymmdd) >= 0;
}

int compareDates(const char* d1, const char* d2) {
    int n1 = dateToDays(d1);
    int n2 = dateToDays(d2);
    if (n1 < n2) return -1;
    if (n1 > n2) return 1;
    return 0;
}

LoanNode::LoanNode(Loan l) {
    data = l;
    next = nullptr;
}

LoanList::LoanList() {
    head = nullptr;
}

LoanList::~LoanList() {
    LoanNode* current = head;
    while (current != nullptr) {
        LoanNode* temp = current;
        current = current->next;
        delete temp;
    }
}

// Thêm phiếu mượn mới vào đầu danh sách liên kết
void LoanList::addLoan(Loan l) {
    LoanNode* newNode = new LoanNode(l);
    newNode->next = head;
    head = newNode;
}

// Thêm vào cuối danh sách (dùng khi đọc file để giữ nguyên thứ tự)
void LoanList::appendLoan(Loan l) {
    LoanNode* newNode = new LoanNode(l);
    if (head == nullptr) {
        head = newNode;
        return;
    }
    LoanNode* current = head;
    while (current->next != nullptr) {
        current = current->next;
    }
    current->next = newNode;
}

// Tìm kiếm phiếu mượn theo Mã phiếu (loanId)
LoanNode* LoanList::searchLoan(const char* loanId) {
    LoanNode* current = head;
    while (current != nullptr) {
        if (strcmp(current->data.id, loanId) == 0) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

// In toàn bộ danh sách phiếu mượn
void LoanList::printLoans() {
    LoanNode* current = head;
    if (current == nullptr) {
        cout << "(Danh sach phieu muon dang trong)\n";
        return;
    }
    while (current != nullptr) {
        cout << "Ma phieu: " << current->data.id
            << " | CCCD: " << current->data.cmnd
            << " | ISBN: " << current->data.isbn
            << " | Ngay muon: " << current->data.borrowDate
            << " | Han tra: " << current->data.dueDate
            << " | Trang thai: " << (current->data.returned ? "Da tra" : "Chua tra");
        if (current->data.returned) {
            cout << " | Ngay tra: " << current->data.returnDate
                << " | Phat: " << current->data.fine << " VND";
        }
        cout << "\n";
        current = current->next;
    }
}

void LoanList::saveToFile(const std::string& filename) {
    std::ofstream outFile(filename, std::ios::binary);
    if (!outFile) return;
    LoanNode* current = head;
    while (current != nullptr) {
        outFile.write(reinterpret_cast<char*>(&(current->data)), sizeof(Loan));
        current = current->next;
    }
    outFile.close();
}

void LoanList::loadFromFile(const std::string& filename) {
    std::ifstream inFile(filename, std::ios::binary);
    if (!inFile) return;
    Loan l;
    while (inFile.read(reinterpret_cast<char*>(&l), sizeof(Loan))) {
        appendLoan(l);
    }
    inFile.close();
}

bool LoanList::returnLoan(const char* loanId, const char* returnDate, double finePerDay,
    double& outFine, char outIsbn[16], char outCmnd[16]) {
    LoanNode* node = searchLoan(loanId);
    if (node == nullptr) {
        cout << "==> Loi: Khong tim thay phieu muon co ma '" << loanId << "'!\n";
        return false;
    }
    if (node->data.returned) {
        cout << "==> Loi: Phieu muon '" << loanId << "' da duoc tra truoc do (Ngay tra: "
            << node->data.returnDate << ")!\n";
        return false;
    }

    int retDays = dateToDays(returnDate);
    if (retDays < 0) {
        cout << "==> Loi: Ngay tra khong hop le (dinh dang YYYY-MM-DD)!\n";
        return false;
    }

    int borrowDays = dateToDays(node->data.borrowDate);
    if (borrowDays >= 0 && retDays < borrowDays) {
        cout << "==> Loi: Ngay tra (" << returnDate << ") khong duoc truoc ngay muon ("
            << node->data.borrowDate << ")!\n";
        return false;
    }

    int dueDays = dateToDays(node->data.dueDate);
    int overdueDays = (dueDays >= 0 && retDays > dueDays) ? (retDays - dueDays) : 0;
    outFine = overdueDays * finePerDay;

    node->data.returned = true;
    node->data.fine = outFine;
    strcpy_s(node->data.returnDate, sizeof(node->data.returnDate), returnDate);

    strcpy_s(outIsbn, 16, node->data.isbn);
    strcpy_s(outCmnd, 16, node->data.cmnd);

    if (overdueDays > 0) {
        cout << "==> Tra sach qua han " << overdueDays << " ngay. Tien phat: " << outFine << " VND\n";
    }
    else {
        cout << "==> Tra sach dung han. Khong phat sinh tien phat.\n";
    }
    return true;
}

bool LoanList::hasActiveLoanForBook(const char* isbn) const {
    LoanNode* current = head;
    while (current != nullptr) {
        if (!current->data.returned && strcmp(current->data.isbn, isbn) == 0) {
            return true;
        }
        current = current->next;
    }
    return false;
}

bool LoanList::isReaderBorrowingBook(const char* cmnd, const char* isbn) const {
    LoanNode* current = head;
    while (current != nullptr) {
        if (!current->data.returned &&
            strcmp(current->data.cmnd, cmnd) == 0 &&
            strcmp(current->data.isbn, isbn) == 0) {
            return true;
        }
        current = current->next;
    }
    return false;
}

int LoanList::countActiveLoansByReader(const char* cmnd) const {
    int total = 0;
    LoanNode* current = head;
    while (current != nullptr) {
        if (!current->data.returned && strcmp(current->data.cmnd, cmnd) == 0) {
            total++;
        }
        current = current->next;
    }
    return total;
}

bool LoanList::hasOverdueLoan(const char* cmnd, const char* currentDate) const {
    int curDays = dateToDays(currentDate);
    if (curDays < 0) return false;
    LoanNode* current = head;
    while (current != nullptr) {
        if (!current->data.returned && strcmp(current->data.cmnd, cmnd) == 0) {
            int dueDays = dateToDays(current->data.dueDate);
            if (dueDays >= 0 && curDays > dueDays) {
                return true;
            }
        }
        current = current->next;
    }
    return false;
}

void LoanList::updateBookIsbn(const char* oldIsbn, const char* newIsbn) {
    LoanNode* current = head;
    while (current != nullptr) {
        if (strcmp(current->data.isbn, oldIsbn) == 0) {
            strcpy_s(current->data.isbn, sizeof(current->data.isbn), newIsbn);
        }
        current = current->next;
    }
}