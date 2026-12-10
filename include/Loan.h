#pragma once
#include "ThuVien.h"
#include <fstream>

struct LoanNode {
    Loan data;
    LoanNode* next;

    LoanNode(Loan l);
};

// Kiểm tra ngày hợp lệ định dạng YYYY-MM-DD và so sánh 2 ngày
bool isValidDate(const char* yyyymmdd);
int compareDates(const char* d1, const char* d2);

class LoanList {
private:
    LoanNode* head;

public:
    LoanList();
    ~LoanList();
    void addLoan(Loan l);
    void appendLoan(Loan l);
    LoanNode* searchLoan(const char* loanId);
    void printLoans();

    LoanNode* getHead() const { return head; }
    bool returnLoan(const char* loanId, const char* returnDate, double finePerDay, double& outFine, char outIsbn[16], char outCmnd[16]);

    // Kiểm tra ràng buộc mượn sách & cập nhật khi đổi ISBN
    bool hasActiveLoanForBook(const char* isbn) const;
    bool isReaderBorrowingBook(const char* cmnd, const char* isbn) const;
    int countActiveLoansByReader(const char* cmnd) const;
    bool hasOverdueLoan(const char* cmnd, const char* currentDate) const;
    void updateBookIsbn(const char* oldIsbn, const char* newIsbn);

    void saveToFile(const std::string& filename);
    void loadFromFile(const std::string& filename);
};