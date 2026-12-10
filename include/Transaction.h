#pragma once
#include "ThuVien.h"
#include <fstream>

class TransactionArray {
private:
    Transaction* arr;
    int capacity;
    int count;

    void resize(); // Hàm tự động nhân đôi kích thước mảng động khi đầy

public:
    TransactionArray(int initCapacity = 10);
    ~TransactionArray();
    void addTransaction(Transaction t);
    void printTransactions();
    void updateBookIsbn(const char* oldIsbn, const char* newIsbn);

    void saveToFile(const std::string& filename);
    void loadFromFile(const std::string& filename);
};