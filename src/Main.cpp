#include <iostream>
#include <fstream>
#include <cstring>
#include <windows.h>
#include "ThuVien.h"
#include "AVL.h"
#include "BST.h"
#include "Reader.h"
#include "Loan.h"
#include "Transaction.h"
#include "Graph.h"
#include "Statistics.h"
#include "Trie.h"
#include "Benchmark.h"

using namespace std;

// Đọc chuỗi an toàn, tránh bị kẹt luồng nhập khi người dùng gõ quá dài
void docChuoi(char s[], int maxLen) {
    cin.getline(s, maxLen);
    if (cin.fail() && !cin.eof()) {
        cin.clear();
        cin.ignore(1000, '\n');
    }
}

// Đọc số nguyên an toàn, tránh lặp vô hạn khi lỡ gõ chữ cái
bool docSoNguyen(int& val) {
    cin >> val;
    if (cin.fail()) {
        if (cin.eof()) {
            val = 0;
            return false;
        }
        cin.clear();
        cin.ignore(1000, '\n');
        return false;
    }
    cin.ignore(1000, '\n');
    return true;
}

// Lưu toàn bộ dữ liệu xuống file nhị phân
void saveAllData(AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList, TransactionArray& transHistory) {
    ofstream bookFile("books.dat", ios::binary);
    if (bookFile) {
        saveAVLToFile(bookRoot, bookFile);
        bookFile.close();
    }
    readerTable.saveToFile("readers.dat");
    loanList.saveToFile("loans.dat");
    transHistory.saveToFile("transactions.dat");
}

int main() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    AVLNode* bookRoot = nullptr;
    ReaderHashTable readerTable;
    LoanList loanList;
    TransactionArray transHistory;
    BookGraph bookGraph;
    BookTrie bookTrie;

    // --- TỰ ĐỘNG LOAD DỮ LIỆU TỪ FILE KHI MỞ APP ---
    bookRoot = loadAVLFromFile("books.dat", bookRoot);
    readerTable.loadFromFile("readers.dat");
    loanList.loadFromFile("loans.dat");
    transHistory.loadFromFile("transactions.dat");
    bookGraph.buildFromAVL(bookRoot);
    bookTrie.buildFromAVL(bookRoot);

    const double FINE_PER_DAY = 5000.0;
    const int MAX_BORROW_BOOKS = 5;
    int choice = -1;

    do {
        cout << "\n======================================\n";
        cout << "     QUAN LY THU VIEN   \n";
        cout << "======================================\n";
        cout << "--- QUAN LY SACH (AVL Tree) ---\n";
        cout << "1. Them sach moi\n";
        cout << "2. In danh muc sach\n";
        cout << "3. Xoa sach theo ISBN\n";
        cout << "4. Tim kiem sach theo ISBN\n";
        cout << "--- QUAN LY DOC GIA (Hash Table) ---\n";
        cout << "5. Them doc gia moi\n";
        cout << "6. In danh sach doc gia\n";
        cout << "7. Tim kiem doc gia theo CCCD\n";
        cout << "8. So sanh Hash Table vs Tim tuan tu\n";
        cout << "--- PHIEU MUON & GIAO DICH ---\n";
        cout << "9. Lap phieu muon sach\n";
        cout << "10. In danh sach phieu muon\n";
        cout << "11. Tim kiem phieu muon theo ma\n";
        cout << "12. Xem lich su giao dich (Dynamic Array)\n";
        cout << "13. Sua thong tin sach theo ISBN\n";
        cout << "14. Tra sach & Tinh tien phat qua han\n";
        cout << "--- GOI Y & THONG KE (TUAN 7) ---\n";
        cout << "15. Goi y sach cung the loai (BFS / DFS)\n";
        cout << "16. Thong ke Top 10 sach & doc gia\n";
        cout << "17. Xuat bao cao Top 10 sach & doc gia ra file\n";
        cout << "--- CTDL MOI (TUAN 8) ---\n";
        cout << "18. Tim nhanh / Goi y ten sach (Trie Autocomplete)\n";
        cout << "--- TOI UU & KIEM THU (TUAN 9) ---\n";
        cout << "19. In danh muc sach theo ten A -> Z (BST)\n";
        cout << "20. Do hieu nang 3 cap CTDL (AVL/BST, Hash, Trie)\n";
        cout << "21. Chay kiem thu toan dien (Unit + Integration Test)\n";
        cout << "0. Thoat va Luu du lieu\n";
        cout << "Nhap lua chon: ";

        if (!docSoNguyen(choice)) {
            if (cin.eof()) {
                choice = 0;
            }
            else {
                choice = -1;
                cout << "==> Loi: Vui long nhap mot so nguyen hop le!\n";
                continue;
            }
        }

        if (choice == 1) {
            Book b;
            cout << "Nhap ma ISBN: "; docChuoi(b.isbn, sizeof(b.isbn));
            if (strlen(b.isbn) == 0) {
                cout << "==> Loi: Ma ISBN khong duoc de trong!\n";
                continue;
            }
            if (searchAVL(bookRoot, b.isbn) != nullptr) {
                cout << "==> Loi: Ma ISBN '" << b.isbn << "' da ton tai!\n";
                continue;
            }

            cout << "Nhap ten sach: "; docChuoi(b.title, sizeof(b.title));
            cout << "Nhap tac gia: "; docChuoi(b.author, sizeof(b.author));
            cout << "Nhap the loai: "; docChuoi(b.genre, sizeof(b.genre));
            cout << "Nhap nam xuat ban: ";
            if (!docSoNguyen(b.year) || b.year <= 0) {
                cout << "==> Loi: Nam xuat ban khong hop le!\n";
                continue;
            }
            cout << "Nhap so luong: ";
            if (!docSoNguyen(b.quantity) || b.quantity <= 0) {
                cout << "==> Loi: So luong phai lon hon 0!\n";
                continue;
            }
            b.available = b.quantity;
            bookRoot = insertAVL(bookRoot, b);
            bookGraph.buildFromAVL(bookRoot);
            bookTrie.insert(b.title, b.isbn);
            saveAllData(bookRoot, readerTable, loanList, transHistory);
            cout << "==> Da them sach thanh cong!\n";
        }
        else if (choice == 2) {
            cout << "\n--- DANH MUC SACH ---\n";
            if (bookRoot == nullptr) cout << "(Trong)\n";
            else inorderAVL(bookRoot);
        }
        else if (choice == 3) {
            char isbn[16];
            cout << "Nhap ISBN sach can xoa: "; docChuoi(isbn, sizeof(isbn));
            AVLNode* target = searchAVL(bookRoot, isbn);
            if (target == nullptr) {
                cout << "==> Loi: Khong tim thay sach co ISBN '" << isbn << "'!\n";
                continue;
            }
            if (target->data.available < target->data.quantity || loanList.hasActiveLoanForBook(isbn)) {
                cout << "==> Loi: Sach '" << target->data.title << "' dang co nguoi muon, khong the xoa!\n";
                continue;
            }
            bookRoot = deleteAVL(bookRoot, isbn);
            bookGraph.buildFromAVL(bookRoot);
            bookTrie.buildFromAVL(bookRoot);
            saveAllData(bookRoot, readerTable, loanList, transHistory);
            cout << "==> Da xoa sach thanh cong!\n";
        }
        else if (choice == 4) {
            char isbn[16];
            cout << "Nhap ISBN can tim: "; docChuoi(isbn, sizeof(isbn));
            AVLNode* found = searchAVL(bookRoot, isbn);
            if (found) {
                cout << "--> Tim thay: " << found->data.title
                    << " | Tac gia: " << found->data.author
                    << " | Con lai: " << found->data.available << "/" << found->data.quantity << "\n";
            }
            else {
                cout << "--> Khong tim thay!\n";
            }
        }
        else if (choice == 5) {
            Reader r;
            cout << "Nhap CCCD/CMND: "; docChuoi(r.cmnd, sizeof(r.cmnd));
            if (strlen(r.cmnd) == 0) {
                cout << "==> Loi: CCCD khong duoc de trong!\n";
                continue;
            }
            if (readerTable.searchReader(r.cmnd) != nullptr) {
                cout << "==> Loi: CCCD nay da ton tai trong he thong!\n";
                continue;
            }

            cout << "Nhap ho va ten: "; docChuoi(r.name, sizeof(r.name));
            cout << "Nhap email: "; docChuoi(r.email, sizeof(r.email));
            cout << "Nhap so dien thoai: "; docChuoi(r.phone, sizeof(r.phone));
            cout << "Nhap loai the (0: SV, 1: GV): ";
            if (!docSoNguyen(r.cardType) || (r.cardType != 0 && r.cardType != 1)) {
                cout << "==> Loi: Loai the chi chon 0 (SV) hoac 1 (GV)!\n";
                continue;
            }

            if (readerTable.insertReader(r)) {
                saveAllData(bookRoot, readerTable, loanList, transHistory);
                cout << "==> Them doc gia thanh cong!\n";
            }
            else {
                cout << "==> Loi: CCCD nay da ton tai trong he thong!\n";
            }
        }
        else if (choice == 6) {
            cout << "\n--- DANH SACH DOC GIA ---\n";
            readerTable.printTable();
        }
        else if (choice == 7) {
            char cmnd[16];
            cout << "Nhap CCCD can tim: "; docChuoi(cmnd, sizeof(cmnd));
            ReaderNode* found = readerTable.searchReader(cmnd);
            if (found) {
                cout << "--> Tim thay! Ho ten: " << found->data.name << "\n";
            }
            else {
                cout << "--> Khong tim thay doc gia nay!\n";
            }
        }
        else if (choice == 8) {
            char cmnd[16];
            cout << "Nhap CCCD can so sanh hieu nang: "; docChuoi(cmnd, sizeof(cmnd));
            readerTable.compareSearch(cmnd);
        }
        else if (choice == 9) {
            Loan l;
            cout << "Nhap ma phieu muon: "; docChuoi(l.id, sizeof(l.id));
            if (strlen(l.id) == 0) {
                cout << "==> Loi: Ma phieu muon khong duoc de trong!\n";
                continue;
            }
            if (loanList.searchLoan(l.id) != nullptr) {
                cout << "==> Loi: Ma phieu muon '" << l.id << "' da ton tai!\n";
                continue;
            }

            cout << "Nhap CCCD doc gia muon: "; docChuoi(l.cmnd, sizeof(l.cmnd));
            if (readerTable.searchReader(l.cmnd) == nullptr) {
                cout << "==> Loi: Doc gia co CCCD '" << l.cmnd << "' chua dang ky!\n";
                continue;
            }

            if (loanList.countActiveLoansByReader(l.cmnd) >= MAX_BORROW_BOOKS) {
                cout << "==> Loi: Doc gia da muon toi da " << MAX_BORROW_BOOKS << " cuon chua tra!\n";
                continue;
            }

            cout << "Nhap ma ISBN sach muon: "; docChuoi(l.isbn, sizeof(l.isbn));
            AVLNode* bookNode = searchAVL(bookRoot, l.isbn);
            if (bookNode == nullptr) {
                cout << "==> Loi: Khong tim thay sach co ISBN '" << l.isbn << "'!\n";
                continue;
            }
            if (bookNode->data.available <= 0) {
                cout << "==> Loi: Sach '" << bookNode->data.title << "' da het ban copy san co!\n";
                continue;
            }
            if (loanList.isReaderBorrowingBook(l.cmnd, l.isbn)) {
                cout << "==> Loi: Doc gia dang muon cuon sach nay va chua tra!\n";
                continue;
            }

            cout << "Nhap ngay muon (YYYY-MM-DD): "; docChuoi(l.borrowDate, sizeof(l.borrowDate));
            if (!isValidDate(l.borrowDate)) {
                cout << "==> Loi: Ngay muon khong hop le (dinh dang YYYY-MM-DD)!\n";
                continue;
            }
            if (loanList.hasOverdueLoan(l.cmnd, l.borrowDate)) {
                cout << "==> Loi: Doc gia dang co sach qua han chua tra, vui long tra sach truoc!\n";
                continue;
            }

            cout << "Nhap ngay hen tra (YYYY-MM-DD): "; docChuoi(l.dueDate, sizeof(l.dueDate));
            if (!isValidDate(l.dueDate)) {
                cout << "==> Loi: Ngay hen tra khong hop le (dinh dang YYYY-MM-DD)!\n";
                continue;
            }
            if (compareDates(l.dueDate, l.borrowDate) < 0) {
                cout << "==> Loi: Ngay hen tra khong duoc nho hon ngay muon!\n";
                continue;
            }

            strcpy_s(l.returnDate, sizeof(l.returnDate), "");
            l.returned = false;
            l.fine = 0.0;

            bookNode->data.available--;
            loanList.addLoan(l);

            Transaction t;
            t.type = 1;
            strcpy_s(t.loanId, sizeof(t.loanId), l.id);
            strcpy_s(t.cmnd, sizeof(t.cmnd), l.cmnd);
            strcpy_s(t.isbn, sizeof(t.isbn), l.isbn);
            strcpy_s(t.date, sizeof(t.date), l.borrowDate);
            t.amount = 0.0;
            transHistory.addTransaction(t);

            saveAllData(bookRoot, readerTable, loanList, transHistory);
            cout << "==> Lap phieu muon thanh cong! So sach con lai: " << bookNode->data.available << "\n";
        }
        else if (choice == 10) {
            cout << "\n--- DANH SACH PHIEU MUON ---\n";
            loanList.printLoans();
        }
        else if (choice == 11) {
            char loanId[12];
            cout << "Nhap ma phieu muon can tim: "; docChuoi(loanId, sizeof(loanId));
            LoanNode* found = loanList.searchLoan(loanId);
            if (found) {
                cout << "--> Tim thay phieu! ISBN: " << found->data.isbn
                    << " | Ngay muon: " << found->data.borrowDate
                    << " | Han tra: " << found->data.dueDate
                    << " | Trang thai: " << (found->data.returned ? "Da tra" : "Chua tra") << "\n";
            }
            else {
                cout << "--> Khong tim thay phieu muon nay!\n";
            }
        }
        else if (choice == 12) {
            cout << "\n--- LICH SU GIAO DICH ---\n";
            transHistory.printTransactions();
        }
        else if (choice == 13) {
            char isbn[16];
            char newIsbn[16] = "";
            cout << "Nhap ISBN sach can sua: ";
            docChuoi(isbn, sizeof(isbn));
            if (editBookAVL(bookRoot, isbn, newIsbn)) {
                loanList.updateBookIsbn(isbn, newIsbn);
                transHistory.updateBookIsbn(isbn, newIsbn);
            }
            bookGraph.buildFromAVL(bookRoot);
            bookTrie.buildFromAVL(bookRoot);
            saveAllData(bookRoot, readerTable, loanList, transHistory);
        }
        else if (choice == 14) {
            char loanId[12];
            char returnDate[11];
            double fine = 0.0;
            char returnedIsbn[16] = "";
            char returnedCmnd[16] = "";

            cout << "Nhap ma phieu muon can tra: ";
            docChuoi(loanId, sizeof(loanId));
            cout << "Nhap ngay tra thuc te (YYYY-MM-DD): ";
            docChuoi(returnDate, sizeof(returnDate));

            if (loanList.returnLoan(loanId, returnDate, FINE_PER_DAY, fine, returnedIsbn, returnedCmnd)) {
                AVLNode* bNode = searchAVL(bookRoot, returnedIsbn);
                if (bNode != nullptr && bNode->data.available < bNode->data.quantity) {
                    bNode->data.available++;
                }

                Transaction tReturn;
                tReturn.type = 2;
                strcpy_s(tReturn.loanId, sizeof(tReturn.loanId), loanId);
                strcpy_s(tReturn.cmnd, sizeof(tReturn.cmnd), returnedCmnd);
                strcpy_s(tReturn.isbn, sizeof(tReturn.isbn), returnedIsbn);
                strcpy_s(tReturn.date, sizeof(tReturn.date), returnDate);
                tReturn.amount = 0.0;
                transHistory.addTransaction(tReturn);

                if (fine > 0.0) {
                    Transaction tFine;
                    tFine.type = 3;
                    strcpy_s(tFine.loanId, sizeof(tFine.loanId), loanId);
                    strcpy_s(tFine.cmnd, sizeof(tFine.cmnd), returnedCmnd);
                    strcpy_s(tFine.isbn, sizeof(tFine.isbn), returnedIsbn);
                    strcpy_s(tFine.date, sizeof(tFine.date), returnDate);
                    tFine.amount = fine;
                    transHistory.addTransaction(tFine);
                }

                saveAllData(bookRoot, readerTable, loanList, transHistory);
            }
        }
        else if (choice == 15) {
            char targetIsbn[16];
            int algoChoice = 0;
            bookGraph.buildFromAVL(bookRoot);
            cout << "Nhap ISBN sach goc de goi y: ";
            docChuoi(targetIsbn, sizeof(targetIsbn));
            cout << "Chon thuat toan (1: BFS, 2: DFS): ";
            if (!docSoNguyen(algoChoice)) {
                cout << "==> Lua chon thuat toan khong hop le!\n";
                continue;
            }

            if (algoChoice == 1) {
                bookGraph.suggestByBFS(targetIsbn, bookRoot, 5);
            }
            else if (algoChoice == 2) {
                bookGraph.suggestByDFS(targetIsbn, bookRoot, 5);
            }
            else {
                cout << "==> Lua chon thuat toan khong hop le!\n";
            }
        }
        else if (choice == 16) {
            printTop10BooksAndReaders(bookRoot, readerTable, loanList);
        }
        else if (choice == 17) {
            char fileName[260];
            cout << "Nhap ten file bao cao (vi du: bao_cao_top10.txt): ";
            docChuoi(fileName, sizeof(fileName));
            if (strlen(fileName) == 0) {
                strcpy_s(fileName, sizeof(fileName), "bao_cao_top10.txt");
            }

            if (exportTop10ReportToFile(bookRoot, readerTable, loanList, fileName)) {
                cout << "==> Xuat bao cao thanh cong ra file: " << fileName << "\n";
            }
            else {
                cout << "==> Loi: Khong mo duoc file de ghi!\n";
            }
        }
        else if (choice == 18) {
            char prefix[96];
            cout << "Nhap tu khoa bat dau ten sach (VD: Lap, Kinh te...): ";
            docChuoi(prefix, sizeof(prefix));
            bookTrie.autocomplete(prefix, bookRoot, 10);
        }
        else if (choice == 19) {
            cout << "\n--- DANH MUC SACH SAP XEP THEO TEN (BST IN-ORDER) ---\n";
            if (bookRoot == nullptr) {
                cout << "(Trong)\n";
            }
            else {
                BSTNode* bstRoot = buildBSTFromAVL(bookRoot);
                inorderBSTByTitle(bstRoot);
                freeBST(bstRoot);
            }
        }
        else if (choice == 20) {
            runPerformanceBenchmark();
        }
        else if (choice == 21) {
            runComprehensiveTests();
        }
        else if (choice == 0) {
            saveAllData(bookRoot, readerTable, loanList, transHistory);
            bookGraph.clear();
            bookTrie.clear();
            freeAVL(bookRoot);
            bookRoot = nullptr;

            cout << "==> Da luu tat ca du lieu xuong file thanh cong. Tam biet!\n";
        }
        else {
            cout << "==> Lua chon khong hop le, vui long chon tu 0 den 21!\n";
        }
    } while (choice != 0);

    return 0;
}