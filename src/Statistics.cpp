#include "Statistics.h"
#include <iostream>
#include <cstring>
#include <fstream>
#include <ctime>

using namespace std;

struct RankEntry {
    char key[32];
    int borrows;
};

static void recordBorrow(RankEntry*& list, int& count, int& cap, const char* key) {
    for (int i = 0; i < count; i++) {
        if (strcmp(list[i].key, key) == 0) {
            list[i].borrows++;
            return;
        }
    }
    if (count == cap) {
        int newCap = cap * 2;
        RankEntry* newList = new RankEntry[newCap];
        for (int i = 0; i < count; i++) newList[i] = list[i];
        delete[] list;
        list = newList;
        cap = newCap;
    }
    strcpy_s(list[count].key, sizeof(list[count].key), key);
    list[count].borrows = 1;
    count++;
}

static void sortDescending(RankEntry list[], int count) {
    for (int i = 0; i < count - 1; i++) {
        for (int j = i + 1; j < count; j++) {
            if (list[j].borrows > list[i].borrows) {
                RankEntry tmp = list[i];
                list[i] = list[j];
                list[j] = tmp;
            }
        }
    }
}

void printTop10BooksAndReaders(AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList) {
    int bookCap = 64, readerCap = 64;
    RankEntry* bookStats = new RankEntry[bookCap];
    RankEntry* readerStats = new RankEntry[readerCap];
    int bookCount = 0;
    int readerCount = 0;

    int totalLoans = 0;
    int activeLoans = 0;
    double totalFines = 0.0;

    LoanNode* curr = loanList.getHead();
    while (curr != nullptr) {
        totalLoans++;
        if (!curr->data.returned) activeLoans++;
        totalFines += curr->data.fine;
        recordBorrow(bookStats, bookCount, bookCap, curr->data.isbn);
        recordBorrow(readerStats, readerCount, readerCap, curr->data.cmnd);
        curr = curr->next;
    }

    sortDescending(bookStats, bookCount);
    sortDescending(readerStats, readerCount);

    cout << "\n================ TONG QUAN MUON - TRA ================\n";
    cout << "Tong phieu muon: " << totalLoans
        << " | Dang muon: " << activeLoans
        << " | Da tra: " << (totalLoans - activeLoans)
        << " | Tong tien phat: " << totalFines << " VND\n";

    cout << "\n================ TOP 10 SACH MUON NHIEU NHAT ================\n";
    if (bookCount == 0) {
        cout << "(Chua co du lieu phieu muon)\n";
    }
    else {
        int limitB = bookCount < 10 ? bookCount : 10;
        for (int i = 0; i < limitB; i++) {
            AVLNode* bNode = searchAVL(bookRoot, bookStats[i].key);
            cout << "Top " << (i + 1) << ": [" << bookStats[i].key << "] "
                << (bNode ? bNode->data.title : "(Sach khong con trong cay)")
                << " -> So luot muon: " << bookStats[i].borrows << "\n";
        }
    }

    cout << "\n=============== TOP 10 DOC GIA MUON NHIEU NHAT ===============\n";
    if (readerCount == 0) {
        cout << "(Chua co du lieu phieu muon)\n";
    }
    else {
        int limitR = readerCount < 10 ? readerCount : 10;
        for (int i = 0; i < limitR; i++) {
            ReaderNode* rNode = readerTable.searchReader(readerStats[i].key);
            cout << "Top " << (i + 1) << ": [" << readerStats[i].key << "] "
                << (rNode ? rNode->data.name : "(Doc gia khong tim thay)")
                << " -> So luot muon: " << readerStats[i].borrows << "\n";
        }
    }

    delete[] bookStats;
    delete[] readerStats;
}

static void writeTop10Report(std::ostream& out, AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList) {
    int bookCap = 64, readerCap = 64;
    RankEntry* bookStats = new RankEntry[bookCap];
    RankEntry* readerStats = new RankEntry[readerCap];
    int bookCount = 0;
    int readerCount = 0;

    int totalLoans = 0;
    int activeLoans = 0;
    double totalFines = 0.0;

    LoanNode* curr = loanList.getHead();
    while (curr != nullptr) {
        totalLoans++;
        if (!curr->data.returned) activeLoans++;
        totalFines += curr->data.fine;
        recordBorrow(bookStats, bookCount, bookCap, curr->data.isbn);
        recordBorrow(readerStats, readerCount, readerCap, curr->data.cmnd);
        curr = curr->next;
    }

    sortDescending(bookStats, bookCount);
    sortDescending(readerStats, readerCount);
    out << "\n================ TONG QUAN MUON - TRA ================\n";
    out << "Tong phieu muon: " << totalLoans
        << " | Dang muon: " << activeLoans
        << " | Da tra: " << (totalLoans - activeLoans)
        << " | Tong tien phat: " << totalFines << " VND\n";

    out << "\n================ TOP 10 SACH MUON NHIEU NHAT ================\n";
    if (bookCount == 0) {
        out << "(Chua co du lieu phieu muon)\n";
    }
    else {
        int limitB = bookCount < 10 ? bookCount : 10;
        for (int i = 0; i < limitB; i++) {
            AVLNode* bNode = searchAVL(bookRoot, bookStats[i].key);
            out << "Top " << (i + 1) << ": [" << bookStats[i].key << "] "
                << (bNode ? bNode->data.title : "(Sach khong con trong cay)")
                << " -> So luot muon: " << bookStats[i].borrows << "\n";
        }
    }

    out << "\n================ TOP 10 DOC GIA MUON NHIEU NHAT ================\n";
    if (readerCount == 0) {
        out << "(Chua co du lieu phieu muon)\n";
    }
    else {
        int limitR = readerCount < 10 ? readerCount : 10;
        for (int i = 0; i < limitR; i++) {
            ReaderNode* rNode = readerTable.searchReader(readerStats[i].key);
            out << "Top " << (i + 1) << ": [" << readerStats[i].key << "] "
                << (rNode ? rNode->data.name : "(Khong tim thay doc gia)")
                << " -> So luot muon: " << readerStats[i].borrows << "\n";
        }
    }

    delete[] bookStats;
    delete[] readerStats;
}

bool exportTop10ReportToFile(AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList, const char* fileName) {
    std::ofstream fout(fileName, std::ios::out);
    if (!fout.is_open()) {
        return false;
    }

    time_t now = time(nullptr);
    tm localTm{};
    localtime_s(&localTm, &now);
    char timeBuf[64];
    strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", &localTm);

    fout << "========================================================\n";
    fout << "          BAO CAO THONG KE THU VIEN (TOP 10)\n";
    fout << "Thoi gian xuat: " << timeBuf << "\n";
    fout << "========================================================\n";

    writeTop10Report(fout, bookRoot, readerTable, loanList);

    fout.close();
    return true;
}

void printBorrowStatsByMonthAndGenre(AVLNode* bookRoot, LoanList& loanList) {
    int monthCap = 32, genreCap = 32;
    RankEntry* monthStats = new RankEntry[monthCap];
    RankEntry* genreStats = new RankEntry[genreCap];
    int monthCount = 0;
    int genreCount = 0;

    LoanNode* curr = loanList.getHead();
    while (curr != nullptr) {
        if (strlen(curr->data.borrowDate) >= 7) {
            char ym[8];
            for (int i = 0; i < 7; i++) ym[i] = curr->data.borrowDate[i];
            ym[7] = '\0';
            recordBorrow(monthStats, monthCount, monthCap, ym);
        }

        AVLNode* bNode = searchAVL(bookRoot, curr->data.isbn);
        if (bNode != nullptr && strlen(bNode->data.genre) > 0) {
            recordBorrow(genreStats, genreCount, genreCap, bNode->data.genre);
        }
        else {
            recordBorrow(genreStats, genreCount, genreCap, "(Khac)");
        }
        curr = curr->next;
    }

    for (int i = 0; i < monthCount - 1; i++) {
        for (int j = i + 1; j < monthCount; j++) {
            if (strcmp(monthStats[j].key, monthStats[i].key) > 0) {
                RankEntry tmp = monthStats[i];
                monthStats[i] = monthStats[j];
                monthStats[j] = tmp;
            }
        }
    }
    sortDescending(genreStats, genreCount);

    cout << "\n================ LUOT MUON THEO THANG ================\n";
    if (monthCount == 0) {
        cout << "(Chua co du lieu phieu muon)\n";
    }
    else {
        for (int i = 0; i < monthCount; i++) {
            cout << "Thang " << monthStats[i].key << " : " << monthStats[i].borrows << " luot muon\n";
        }
    }

    cout << "\n=============== LUOT MUON THEO THE LOAI ===============\n";
    if (genreCount == 0) {
        cout << "(Chua co du lieu phieu muon)\n";
    }
    else {
        for (int i = 0; i < genreCount; i++) {
            cout << "The loai " << genreStats[i].key << " : " << genreStats[i].borrows << " luot muon\n";
        }
    }

    delete[] monthStats;
    delete[] genreStats;
}

void suggestRelatedBooksByHistory(const char* targetIsbn, AVLNode* bookRoot, LoanList& loanList, int maxSuggest) {
    if (searchAVL(bookRoot, targetIsbn) == nullptr) {
        cout << "==> Khong tim thay sach co ISBN '" << targetIsbn << "'!\n";
        return;
    }

    int readerCap = 64, readerCount = 0;
    RankEntry* readers = new RankEntry[readerCap];

    LoanNode* curr = loanList.getHead();
    while (curr != nullptr) {
        if (strcmp(curr->data.isbn, targetIsbn) == 0) {
            recordBorrow(readers, readerCount, readerCap, curr->data.cmnd);
        }
        curr = curr->next;
    }

    if (readerCount == 0) {
        cout << "\n--- GOI Y SACH LIEN QUAN THEO LICH SU MUON ---\n";
        cout << "(Chua co lich su doc gia muon sach nay de phan tich)\n";
        delete[] readers;
        return;
    }

    int relatedCap = 64, relatedCount = 0;
    RankEntry* related = new RankEntry[relatedCap];

    curr = loanList.getHead();
    while (curr != nullptr) {
        if (strcmp(curr->data.isbn, targetIsbn) != 0) {
            bool isSameReader = false;
            for (int i = 0; i < readerCount; i++) {
                if (strcmp(curr->data.cmnd, readers[i].key) == 0) {
                    isSameReader = true;
                    break;
                }
            }
            if (isSameReader) {
                recordBorrow(related, relatedCount, relatedCap, curr->data.isbn);
            }
        }
        curr = curr->next;
    }

    sortDescending(related, relatedCount);

    cout << "\n--- SACH LIEN QUAN HAY DUOC MUON CUNG [" << targetIsbn << "] ---\n";
    if (relatedCount == 0) {
        cout << "(Nhung doc gia muon sach nay chua muon them sach nao khac)\n";
    }
    else {
        int limit = relatedCount < maxSuggest ? relatedCount : maxSuggest;
        for (int i = 0; i < limit; i++) {
            AVLNode* bNode = searchAVL(bookRoot, related[i].key);
            if (bNode != nullptr) {
                cout << (i + 1) << ". [" << bNode->data.isbn << "] " << bNode->data.title
                    << " | The loai: " << bNode->data.genre
                    << " | Cung muon: " << related[i].borrows << " luot\n";
            }
        }
    }

    delete[] readers;
    delete[] related;
}