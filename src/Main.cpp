#include <iostream>
#include <fstream>
#include <cstring>
#include <ctime>
#include <cstdio>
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

const double FINE_PER_DAY = 5000.0;
const int MAX_BORROW_BOOKS = 5;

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

// Lưu toàn bộ dữ liệu xuống 4 file nhị phân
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

static bool copyBinaryFile(const char* src, const char* dst) {
    ifstream fin(src, ios::binary);
    if (!fin.is_open()) return false;
    ofstream fout(dst, ios::binary);
    if (!fout.is_open()) {
        fin.close();
        return false;
    }
    char buf[4096];
    while (fin.read(buf, sizeof(buf))) {
        fout.write(buf, fin.gcount());
    }
    if (fin.gcount() > 0) {
        fout.write(buf, fin.gcount());
    }
    fin.close();
    fout.close();
    return true;
}

// Sao lưu (backup) toàn bộ dữ liệu theo ngày hiện tại YYYY-MM-DD
void backupDataByDate(AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList, TransactionArray& transHistory) {
    saveAllData(bookRoot, readerTable, loanList, transHistory);

    time_t now = time(nullptr);
    tm localTm{};
    localtime_s(&localTm, &now);
    char dateBuf[16];
    strftime(dateBuf, sizeof(dateBuf), "%Y-%m-%d", &localTm);

    const char* files[4] = { "books.dat", "readers.dat", "loans.dat", "transactions.dat" };
    int okCount = 0;
    cout << "\n--- SAO LUU DU LIEU THEO NGAY (" << dateBuf << ") ---\n";
    for (int i = 0; i < 4; i++) {
        char bakName[64];
        sprintf_s(bakName, sizeof(bakName), "backup_%s_%s", dateBuf, files[i]);
        if (copyBinaryFile(files[i], bakName)) {
            cout << "  + Da sao luu: " << bakName << "\n";
            okCount++;
        }
        else {
            cout << "  - Chua co file goc de sao luu: " << files[i] << "\n";
        }
    }
    cout << "==> Hoan tat sao luu " << okCount << "/4 tep du lieu!\n";
}

// Hàm dùng chung cho chức năng Lập phiếu mượn (Admin nhập CCCD, Độc giả tự dùng CCCD của mình)
void xuLyLapPhieuMuon(const char* fixedCmnd, AVLNode* bookRoot, ReaderHashTable& readerTable,
    LoanList& loanList, TransactionArray& transHistory) {
    Loan l;
    cout << "Nhap ma phieu muon: ";
    docChuoi(l.id, sizeof(l.id));
    if (strlen(l.id) == 0) {
        cout << "==> Loi: Ma phieu muon khong duoc de trong!\n";
        return;
    }
    if (loanList.searchLoan(l.id) != nullptr) {
        cout << "==> Loi: Ma phieu muon '" << l.id << "' da ton tai!\n";
        return;
    }

    if (fixedCmnd != nullptr) {
        strcpy_s(l.cmnd, sizeof(l.cmnd), fixedCmnd);
    }
    else {
        cout << "Nhap CCCD doc gia muon: ";
        docChuoi(l.cmnd, sizeof(l.cmnd));
    }

    if (readerTable.searchReader(l.cmnd) == nullptr) {
        cout << "==> Loi: Doc gia co CCCD '" << l.cmnd << "' chua dang ky!\n";
        return;
    }
    if (loanList.countActiveLoansByReader(l.cmnd) >= MAX_BORROW_BOOKS) {
        cout << "==> Loi: Doc gia da muon toi da " << MAX_BORROW_BOOKS << " cuon chua tra!\n";
        return;
    }

    cout << "Nhap ma ISBN sach muon: ";
    docChuoi(l.isbn, sizeof(l.isbn));
    AVLNode* bookNode = searchAVL(bookRoot, l.isbn);
    if (bookNode == nullptr) {
        cout << "==> Loi: Khong tim thay sach co ISBN '" << l.isbn << "'!\n";
        return;
    }
    if (bookNode->data.available <= 0) {
        cout << "==> Loi: Sach '" << bookNode->data.title << "' da het ban copy san co!\n";
        return;
    }
    if (loanList.isReaderBorrowingBook(l.cmnd, l.isbn)) {
        cout << "==> Loi: Doc gia dang muon cuon sach nay va chua tra!\n";
        return;
    }

    cout << "Nhap ngay muon (YYYY-MM-DD): ";
    docChuoi(l.borrowDate, sizeof(l.borrowDate));
    if (!isValidDate(l.borrowDate)) {
        cout << "==> Loi: Ngay muon khong hop le (dinh dang YYYY-MM-DD)!\n";
        return;
    }
    if (loanList.hasOverdueLoan(l.cmnd, l.borrowDate)) {
        cout << "==> Loi: Doc gia dang co sach qua han chua tra, vui long tra sach truoc!\n";
        return;
    }

    cout << "Nhap ngay hen tra (YYYY-MM-DD): ";
    docChuoi(l.dueDate, sizeof(l.dueDate));
    if (!isValidDate(l.dueDate)) {
        cout << "==> Loi: Ngay hen tra khong hop le (dinh dang YYYY-MM-DD)!\n";
        return;
    }
    if (compareDates(l.dueDate, l.borrowDate) < 0) {
        cout << "==> Loi: Ngay hen tra khong duoc nho hon ngay muon!\n";
        return;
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

// ----------------- CÁC MENU CON CỦA ADMIN / THỦ THƯ -----------------
void menuQuanLySach(AVLNode*& bookRoot, ReaderHashTable& readerTable, LoanList& loanList,
    TransactionArray& transHistory, BookGraph& bookGraph, BookTrie& bookTrie) {
    int c = -1;
    do {
        cout << "\n--- [1] QUAN LY SACH (AVL / BST / TRIE) ---\n";
        cout << "1. Them sach moi\n";
        cout << "2. Xoa sach theo ISBN\n";
        cout << "3. Sua thong tin sach theo ISBN\n";
        cout << "4. Tim kiem sach theo Ma ISBN\n";
        cout << "5. In danh muc sach sap xep theo ISBN (AVL)\n";
        cout << "6. In danh muc sach sap xep theo Ten A -> Z (BST)\n";
        cout << "7. Tim sach theo tien to ten (Trie Autocomplete)\n";
        cout << "8. Export danh muc sach ra file van ban (.txt)\n";
        cout << "9. Import danh muc sach tu file van ban (.txt)\n";
        cout << "0. Quay lai Menu quan tri\n";
        cout << "-> Nhap lua chon: ";
        if (!docSoNguyen(c)) {
            if (cin.eof()) return;
            c = -1;
            cout << "==> Loi: Vui long nhap so nguyen!\n";
            continue;
        }

        if (c == 1) {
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
        else if (c == 2) {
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
        else if (c == 3) {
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
        else if (c == 4) {
            char isbn[16];
            cout << "Nhap ISBN can tim: "; docChuoi(isbn, sizeof(isbn));
            AVLNode* found = searchAVL(bookRoot, isbn);
            if (found) {
                cout << "--> Tim thay: " << found->data.title
                    << " | Tac gia: " << found->data.author
                    << " | The loai: " << found->data.genre
                    << " | Con lai: " << found->data.available << "/" << found->data.quantity << "\n";
            }
            else {
                cout << "--> Khong tim thay!\n";
            }
        }
        else if (c == 5) {
            cout << "\n--- DANH MUC SACH (AVL - SAP XEP THEO ISBN) ---\n";
            if (bookRoot == nullptr) cout << "(Trong)\n";
            else inorderAVL(bookRoot);
        }
        else if (c == 6) {
            cout << "\n--- DANH MUC SACH (BST - SAP XEP THEO TEN A -> Z) ---\n";
            if (bookRoot == nullptr) cout << "(Trong)\n";
            else {
                BSTNode* bstRoot = buildBSTFromAVL(bookRoot);
                inorderBSTByTitle(bstRoot);
                freeBST(bstRoot);
            }
        }
        else if (c == 7) {
            char prefix[96];
            cout << "Nhap tu khoa bat dau ten sach (VD: Lap, Kinh te...): ";
            docChuoi(prefix, sizeof(prefix));
            bookTrie.autocomplete(prefix, bookRoot, 10);
        }
        else if (c == 8) {
            char fileName[260];
            cout << "Nhap ten file xuat (mac dinh books_export.txt): ";
            docChuoi(fileName, sizeof(fileName));
            if (strlen(fileName) == 0) strcpy_s(fileName, sizeof(fileName), "books_export.txt");
            if (exportBooksToText(bookRoot, fileName)) {
                cout << "==> Da export danh muc sach ra file: " << fileName << "\n";
            }
            else {
                cout << "==> Loi: Khong mo duoc file de ghi!\n";
            }
        }
        else if (c == 9) {
            char fileName[260];
            cout << "Nhap ten file can import (VD: books_export.txt): ";
            docChuoi(fileName, sizeof(fileName));
            int added = importBooksFromText(bookRoot, fileName);
            if (added < 0) {
                cout << "==> Loi: Khong mo duoc file '" << fileName << "'!\n";
            }
            else {
                bookGraph.buildFromAVL(bookRoot);
                bookTrie.buildFromAVL(bookRoot);
                saveAllData(bookRoot, readerTable, loanList, transHistory);
                cout << "==> Da import thanh cong " << added << " sach moi!\n";
            }
        }
        else if (c != 0) {
            cout << "==> Lua chon khong hop le!\n";
        }
    } while (c != 0);
}

void menuQuanLyDocGia(AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList, TransactionArray& transHistory) {
    int c = -1;
    do {
        cout << "\n--- [2] QUAN LY DOC GIA (HASH TABLE) ---\n";
        cout << "1. Them doc gia moi\n";
        cout << "2. Xoa doc gia theo CCCD\n";
        cout << "3. Sua thong tin doc gia theo CCCD\n";
        cout << "4. In danh sach doc gia\n";
        cout << "5. Tim kiem doc gia theo CCCD\n";
        cout << "6. Thong ke doc gia theo loai the (SV / GV)\n";
        cout << "7. So sanh hieu nang Hash Table vs Tim tuan tu\n";
        cout << "0. Quay lai Menu quan tri\n";
        cout << "-> Nhap lua chon: ";
        if (!docSoNguyen(c)) {
            if (cin.eof()) return;
            c = -1;
            cout << "==> Loi: Vui long nhap so nguyen!\n";
            continue;
        }

        if (c == 1) {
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
        }
        else if (c == 2) {
            char cmnd[16];
            cout << "Nhap CCCD doc gia can xoa: "; docChuoi(cmnd, sizeof(cmnd));
            if (readerTable.searchReader(cmnd) == nullptr) {
                cout << "==> Loi: Khong tim thay doc gia co CCCD '" << cmnd << "'!\n";
                continue;
            }
            if (loanList.countActiveLoansByReader(cmnd) > 0) {
                cout << "==> Loi: Doc gia nay dang muon sach chua tra, khong the xoa!\n";
                continue;
            }
            if (readerTable.deleteReader(cmnd)) {
                saveAllData(bookRoot, readerTable, loanList, transHistory);
                cout << "==> Da xoa doc gia thanh cong!\n";
            }
        }
        else if (c == 3) {
            char cmnd[16];
            cout << "Nhap CCCD doc gia can sua: "; docChuoi(cmnd, sizeof(cmnd));
            if (readerTable.editReader(cmnd)) {
                saveAllData(bookRoot, readerTable, loanList, transHistory);
            }
        }
        else if (c == 4) {
            cout << "\n--- DANH SACH DOC GIA ---\n";
            readerTable.printTable();
        }
        else if (c == 5) {
            char cmnd[16];
            cout << "Nhap CCCD can tim: "; docChuoi(cmnd, sizeof(cmnd));
            ReaderNode* found = readerTable.searchReader(cmnd);
            if (found) {
                cout << "--> Tim thay! Ho ten: " << found->data.name
                    << " | Email: " << found->data.email
                    << " | SDT: " << found->data.phone
                    << " | Loai the: " << (found->data.cardType == 0 ? "SV" : "GV") << "\n";
            }
            else {
                cout << "--> Khong tim thay doc gia nay!\n";
            }
        }
        else if (c == 6) {
            readerTable.printStatsByCardType();
        }
        else if (c == 7) {
            char cmnd[16];
            cout << "Nhap CCCD can so sanh hieu nang: "; docChuoi(cmnd, sizeof(cmnd));
            readerTable.compareSearch(cmnd);
        }
        else if (c != 0) {
            cout << "==> Lua chon khong hop le!\n";
        }
    } while (c != 0);
}

void menuMuonTra(AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList, TransactionArray& transHistory) {
    int c = -1;
    do {
        cout << "\n--- [3] MUON - TRA SACH & GIAO DICH ---\n";
        cout << "1. Lap phieu muon sach (Kiem tra rang buoc)\n";
        cout << "2. Tra sach & Tinh tien phat qua han\n";
        cout << "3. In danh sach phieu muon\n";
        cout << "4. Tim kiem phieu muon theo ma\n";
        cout << "5. Xem lich su giao dich (Dynamic Array)\n";
        cout << "0. Quay lai Menu quan tri\n";
        cout << "-> Nhap lua chon: ";
        if (!docSoNguyen(c)) {
            if (cin.eof()) return;
            c = -1;
            cout << "==> Loi: Vui long nhap so nguyen!\n";
            continue;
        }

        if (c == 1) {
            xuLyLapPhieuMuon(nullptr, bookRoot, readerTable, loanList, transHistory);
        }
        else if (c == 2) {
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
        else if (c == 3) {
            cout << "\n--- DANH SACH PHIEU MUON ---\n";
            loanList.printLoans();
        }
        else if (c == 4) {
            char loanId[12];
            cout << "Nhap ma phieu muon can tim: "; docChuoi(loanId, sizeof(loanId));
            LoanNode* found = loanList.searchLoan(loanId);
            if (found) {
                cout << "--> Tim thay phieu! CCCD: " << found->data.cmnd
                    << " | ISBN: " << found->data.isbn
                    << " | Ngay muon: " << found->data.borrowDate
                    << " | Han tra: " << found->data.dueDate
                    << " | Trang thai: " << (found->data.returned ? "Da tra" : "Chua tra") << "\n";
            }
            else {
                cout << "--> Khong tim thay phieu muon nay!\n";
            }
        }
        else if (c == 5) {
            cout << "\n--- LICH SU GIAO DICH ---\n";
            transHistory.printTransactions();
        }
        else if (c != 0) {
            cout << "==> Lua chon khong hop le!\n";
        }
    } while (c != 0);
}

void menuThongKeBaoCao(AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList) {
    int c = -1;
    do {
        cout << "\n--- [4] THONG KE - BAO CAO ---\n";
        cout << "1. Dem luot muon theo Thang & The loai\n";
        cout << "2. Thong ke Top 10 sach & doc gia muon nhieu nhat\n";
        cout << "3. Xuat bao cao Top 10 ra file van ban (.txt)\n";
        cout << "0. Quay lai Menu quan tri\n";
        cout << "-> Nhap lua chon: ";
        if (!docSoNguyen(c)) {
            if (cin.eof()) return;
            c = -1;
            cout << "==> Loi: Vui long nhap so nguyen!\n";
            continue;
        }

        if (c == 1) {
            printBorrowStatsByMonthAndGenre(bookRoot, loanList);
        }
        else if (c == 2) {
            printTop10BooksAndReaders(bookRoot, readerTable, loanList);
        }
        else if (c == 3) {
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
        else if (c != 0) {
            cout << "==> Lua chon khong hop le!\n";
        }
    } while (c != 0);
}

void menuGoiYNangCao(AVLNode* bookRoot, LoanList& loanList, BookGraph& bookGraph, BookTrie& bookTrie) {
    int c = -1;
    do {
        cout << "\n--- [5] GOI Y & TIM KIEM NANG CAO ---\n";
        cout << "1. Goi y sach cung the loai (Do thi BFS / DFS)\n";
        cout << "2. Tim sach theo tien to ten (Trie Autocomplete)\n";
        cout << "3. Tim sach lien quan dua tren lich su muon\n";
        cout << "0. Quay lai Menu quan tri\n";
        cout << "-> Nhap lua chon: ";
        if (!docSoNguyen(c)) {
            if (cin.eof()) return;
            c = -1;
            cout << "==> Loi: Vui long nhap so nguyen!\n";
            continue;
        }

        if (c == 1) {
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
            if (algoChoice == 1) bookGraph.suggestByBFS(targetIsbn, bookRoot, 5);
            else if (algoChoice == 2) bookGraph.suggestByDFS(targetIsbn, bookRoot, 5);
            else cout << "==> Lua chon thuat toan khong hop le!\n";
        }
        else if (c == 2) {
            char prefix[96];
            cout << "Nhap tu khoa bat dau ten sach (VD: Lap, Kinh te...): ";
            docChuoi(prefix, sizeof(prefix));
            bookTrie.autocomplete(prefix, bookRoot, 10);
        }
        else if (c == 3) {
            char targetIsbn[16];
            cout << "Nhap ISBN sach goc de tim sach lien quan: ";
            docChuoi(targetIsbn, sizeof(targetIsbn));
            suggestRelatedBooksByHistory(targetIsbn, bookRoot, loanList, 5);
        }
        else if (c != 0) {
            cout << "==> Lua chon khong hop le!\n";
        }
    } while (c != 0);
}

void menuHeThong(AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList, TransactionArray& transHistory) {
    int c = -1;
    do {
        cout << "\n--- [6] LUU TRU, DO HIEU NANG & KIEM THU ---\n";
        cout << "1. Luu du lieu ngay xuong file nhi phan (.dat)\n";
        cout << "2. Sao luu (Backup) du lieu theo ngay\n";
        cout << "3. Do hieu nang 3 cap CTDL (AVL/BST, Hash, Trie)\n";
        cout << "4. Chay kiem thu toan dien (Unit + Integration Test)\n";
        cout << "0. Quay lai Menu quan tri\n";
        cout << "-> Nhap lua chon: ";
        if (!docSoNguyen(c)) {
            if (cin.eof()) return;
            c = -1;
            cout << "==> Loi: Vui long nhap so nguyen!\n";
            continue;
        }

        if (c == 1) {
            saveAllData(bookRoot, readerTable, loanList, transHistory);
            cout << "==> Da luu du lieu xuong 4 file .dat thanh cong!\n";
        }
        else if (c == 2) {
            backupDataByDate(bookRoot, readerTable, loanList, transHistory);
        }
        else if (c == 3) {
            runPerformanceBenchmark();
        }
        else if (c == 4) {
            runComprehensiveTests();
        }
        else if (c != 0) {
            cout << "==> Lua chon khong hop le!\n";
        }
    } while (c != 0);
}

void runAdminPortal(AVLNode*& bookRoot, ReaderHashTable& readerTable, LoanList& loanList,
    TransactionArray& transHistory, BookGraph& bookGraph, BookTrie& bookTrie) {
    int choice = -1;
    do {
        cout << "\n============================================================\n";
        cout << "            MENU QUAN TRI - DANH CHO THU THU / ADMIN        \n";
        cout << "============================================================\n";
        cout << "[1] QUAN LY SACH (Them/Xoa/Sua/AVL/BST/Trie/Import-Export)\n";
        cout << "[2] QUAN LY DOC GIA (Them/Xoa/Sua/Hash/Thong ke the)\n";
        cout << "[3] MUON - TRA SACH & LICH SU GIAO DICH\n";
        cout << "[4] THONG KE - BAO CAO (Thang/The loai/Top 10/Xuat file)\n";
        cout << "[5] GOI Y & TIM KIEM NANG CAO (Graph/Trie/Lich su muon)\n";
        cout << "[6] LUU TRU, BACKUP, DO HIEU NANG & KIEM THU\n";
        cout << "[0] Dang xuat (Quay lai man hinh chinh)\n";
        cout << "============================================================\n";
        cout << "-> Nhap lua chon cua ban: ";
        if (!docSoNguyen(choice)) {
            if (cin.eof()) return;
            choice = -1;
            cout << "==> Loi: Vui long nhap mot so nguyen hop le!\n";
            continue;
        }

        switch (choice) {
        case 1: menuQuanLySach(bookRoot, readerTable, loanList, transHistory, bookGraph, bookTrie); break;
        case 2: menuQuanLyDocGia(bookRoot, readerTable, loanList, transHistory); break;
        case 3: menuMuonTra(bookRoot, readerTable, loanList, transHistory); break;
        case 4: menuThongKeBaoCao(bookRoot, readerTable, loanList); break;
        case 5: menuGoiYNangCao(bookRoot, loanList, bookGraph, bookTrie); break;
        case 6: menuHeThong(bookRoot, readerTable, loanList, transHistory); break;
        case 0: cout << "==> Da dang xuat khoi tai khoan Quan tri.\n"; break;
        default: cout << "==> Lua chon khong hop le!\n"; break;
        }
    } while (choice != 0);
}

// ----------------- MENU DÀNH CHO ĐỘC GIẢ -----------------
void runReaderPortal(const char* readerCmnd, AVLNode* bookRoot, ReaderHashTable& readerTable,
    LoanList& loanList, TransactionArray& transHistory, BookGraph& bookGraph, BookTrie& bookTrie) {
    int choice = -1;
    do {
        ReaderNode* me = readerTable.searchReader(readerCmnd);
        cout << "\n============================================================\n";
        cout << "       CONG THONG TIN DOC GIA: " << (me ? me->data.name : readerCmnd) << "\n";
        cout << "============================================================\n";
        cout << "[1] TRA CUU & TIM KIEM SACH\n";
        cout << "[2] QUAN LY MUON SACH CA NHAN\n";
        cout << "[3] THONG TIN TAI KHOAN\n";
        cout << "[0] Dang xuat (Quay lai man hinh chinh)\n";
        cout << "============================================================\n";
        cout << "-> Nhap lua chon cua ban: ";
        if (!docSoNguyen(choice)) {
            if (cin.eof()) return;
            choice = -1;
            cout << "==> Loi: Vui long nhap so nguyen!\n";
            continue;
        }

        if (choice == 1) {
            int sub = -1;
            do {
                cout << "\n--- [1] TRA CUU & TIM KIEM SACH ---\n";
                cout << "1. In danh muc sach theo ISBN (AVL)\n";
                cout << "2. In danh muc sach theo Ten A -> Z (BST)\n";
                cout << "3. Tim kiem sach theo Ma ISBN\n";
                cout << "4. Tim sach theo tien to ten (Trie Autocomplete)\n";
                cout << "5. Xem goi y sach cung the loai (Graph) / Sach lien quan\n";
                cout << "0. Quay lai\n";
                cout << "-> Nhap lua chon: ";
                if (!docSoNguyen(sub)) {
                    if (cin.eof()) return;
                    sub = -1;
                    continue;
                }
                if (sub == 1) {
                    if (bookRoot == nullptr) cout << "(Trong)\n";
                    else inorderAVL(bookRoot);
                }
                else if (sub == 2) {
                    if (bookRoot == nullptr) cout << "(Trong)\n";
                    else {
                        BSTNode* bst = buildBSTFromAVL(bookRoot);
                        inorderBSTByTitle(bst);
                        freeBST(bst);
                    }
                }
                else if (sub == 3) {
                    char isbn[16];
                    cout << "Nhap ISBN can tim: "; docChuoi(isbn, sizeof(isbn));
                    AVLNode* found = searchAVL(bookRoot, isbn);
                    if (found) cout << "--> " << found->data.title << " | Con lai: " << found->data.available << "\n";
                    else cout << "--> Khong tim thay!\n";
                }
                else if (sub == 4) {
                    char prefix[96];
                    cout << "Nhap tu khoa bat dau ten sach: "; docChuoi(prefix, sizeof(prefix));
                    bookTrie.autocomplete(prefix, bookRoot, 10);
                }
                else if (sub == 5) {
                    char isbn[16];
                    cout << "Nhap ISBN sach goc: "; docChuoi(isbn, sizeof(isbn));
                    bookGraph.buildFromAVL(bookRoot);
                    bookGraph.suggestByBFS(isbn, bookRoot, 5);
                    suggestRelatedBooksByHistory(isbn, bookRoot, loanList, 5);
                }
            } while (sub != 0);
        }
        else if (choice == 2) {
            int sub = -1;
            do {
                cout << "\n--- [2] QUAN LY MUON SACH CA NHAN ---\n";
                cout << "1. Xem cac phieu muon & tien phat cua toi\n";
                cout << "2. Dang ky muon sach moi\n";
                cout << "0. Quay lai\n";
                cout << "-> Nhap lua chon: ";
                if (!docSoNguyen(sub)) {
                    if (cin.eof()) return;
                    sub = -1;
                    continue;
                }
                if (sub == 1) {
                    cout << "\n--- PHIEU MUON CUA DOC GIA [" << readerCmnd << "] ---\n";
                    LoanNode* curr = loanList.getHead();
                    int cnt = 0;
                    while (curr != nullptr) {
                        if (strcmp(curr->data.cmnd, readerCmnd) == 0) {
                            cnt++;
                            cout << "Ma phieu: " << curr->data.id
                                << " | ISBN: " << curr->data.isbn
                                << " | Muon: " << curr->data.borrowDate
                                << " | Han tra: " << curr->data.dueDate
                                << " | Trang thai: " << (curr->data.returned ? "Da tra" : "Dang muon");
                            if (curr->data.returned) {
                                cout << " | Ngay tra: " << curr->data.returnDate
                                    << " | Phat: " << curr->data.fine << " VND";
                            }
                            cout << "\n";
                        }
                        curr = curr->next;
                    }
                    if (cnt == 0) cout << "(Ban chua co phieu muon nao)\n";
                }
                else if (sub == 2) {
                    xuLyLapPhieuMuon(readerCmnd, bookRoot, readerTable, loanList, transHistory);
                }
            } while (sub != 0);
        }
        else if (choice == 3) {
            if (me) {
                cout << "\n--- THONG TIN THE DOC GIA ---\n";
                cout << "CCCD/CMND : " << me->data.cmnd << "\n";
                cout << "Ho va ten : " << me->data.name << "\n";
                cout << "Email     : " << me->data.email << "\n";
                cout << "So DT     : " << me->data.phone << "\n";
                cout << "Loai the  : " << (me->data.cardType == 0 ? "Sinh vien" : "Giang vien") << "\n";
            }
        }
    } while (choice != 0);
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

    int mainChoice = -1;
    do {
        cout << "\n============================================================\n";
        cout << "           HE THONG QUAN LY THU VIEN (LIBRARY)              \n";
        cout << "============================================================\n";
        cout << "[1] Dang nhap Thu thu / Admin\n";
        cout << "[2] Dang nhap Doc gia (Bang so CCCD)\n";
        cout << "[0] Thoat chuong trinh va Luu du lieu\n";
        cout << "============================================================\n";
        cout << "-> Lua chon cua ban: ";

        if (!docSoNguyen(mainChoice)) {
            if (cin.eof()) {
                mainChoice = 0;
            }
            else {
                mainChoice = -1;
                cout << "==> Loi: Vui long nhap mot so nguyen hop le!\n";
                continue;
            }
        }

        if (mainChoice == 1) {
            char user[32], pass[32];
            cout << "(Tai khoan mac dinh: admin / 123456)\n";
            cout << "Ten dang nhap: "; docChuoi(user, sizeof(user));
            cout << "Mat khau     : "; docChuoi(pass, sizeof(pass));
            if (strcmp(user, "admin") == 0 && strcmp(pass, "123456") == 0) {
                runAdminPortal(bookRoot, readerTable, loanList, transHistory, bookGraph, bookTrie);
            }
            else {
                cout << "==> Loi: Sai ten dang nhap hoac mat khau!\n";
            }
        }
        else if (mainChoice == 2) {
            char cmnd[16];
            cout << "Nhap so CCCD/CMND doc gia: ";
            docChuoi(cmnd, sizeof(cmnd));
            if (readerTable.searchReader(cmnd) != nullptr) {
                runReaderPortal(cmnd, bookRoot, readerTable, loanList, transHistory, bookGraph, bookTrie);
            }
            else {
                cout << "==> Loi: Khong tim thay doc gia co CCCD '" << cmnd << "'!\n";
            }
        }
        else if (mainChoice == 0) {
            saveAllData(bookRoot, readerTable, loanList, transHistory);
            bookGraph.clear();
            bookTrie.clear();
            freeAVL(bookRoot);
            bookRoot = nullptr;
            cout << "==> Da luu tat ca du lieu xuong file thanh cong. Tam biet!\n";
        }
        else {
            cout << "==> Lua chon khong hop le!\n";
        }
    } while (mainChoice != 0);

    return 0;
}