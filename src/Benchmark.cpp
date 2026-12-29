#include "Benchmark.h"
#include "ThuVien.h"
#include "AVL.h"
#include "BST.h"
#include "Reader.h"
#include "Loan.h"
#include "Transaction.h"
#include "Graph.h"
#include "Trie.h"
#include "Statistics.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cstring>
#include <cstdio>
#include <windows.h>

using namespace std;

static double getElapsedMs(LARGE_INTEGER start, LARGE_INTEGER end, LARGE_INTEGER freq) {
    return (double)(end.QuadPart - start.QuadPart) * 1000.0 / (double)freq.QuadPart;
}

static AVLNode* searchAVLWithSteps(AVLNode* root, const char* isbn, int& steps) {
    steps = 0;
    AVLNode* curr = root;
    while (curr != nullptr) {
        steps++;
        int cmp = strcmp(isbn, curr->data.isbn);
        if (cmp == 0) return curr;
        if (cmp < 0) curr = curr->left;
        else curr = curr->right;
    }
    return nullptr;
}

static bool startsWithInsensitive(const char* text, const char* prefix, int& charChecks) {
    for (int i = 0; prefix[i] != '\0'; i++) {
        charChecks++;
        if (text[i] == '\0') return false;
        char ca = text[i];
        char cb = prefix[i];
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca + ('a' - 'A'));
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb + ('a' - 'A'));
        if (ca != cb) return false;
    }
    return true;
}

static int linearPrefixSearchCount(Book books[], int n, const char* prefix, int& steps) {
    int matches = 0;
    steps = 0;
    for (int i = 0; i < n; i++) {
        steps++;
        int dummy = 0;
        if (startsWithInsensitive(books[i].title, prefix, dummy)) {
            matches++;
        }
    }
    return matches;
}

void runPerformanceBenchmark() {
    LARGE_INTEGER freq, t1, t2;
    QueryPerformanceFrequency(&freq);

    const int N_BOOKS = 2000;
    const int N_READERS = 2000;
    const int N_QUERIES = 1000;

    Book* sampleBooks = new Book[N_BOOKS];
    for (int i = 0; i < N_BOOKS; i++) {
        sprintf_s(sampleBooks[i].isbn, sizeof(sampleBooks[i].isbn), "ISBN%05d", i + 1);
        sprintf_s(sampleBooks[i].title, sizeof(sampleBooks[i].title), "Sach_%05d_LapTrinh", i + 1);
        strcpy_s(sampleBooks[i].author, sizeof(sampleBooks[i].author), "Tac Gia Mau");
        strcpy_s(sampleBooks[i].genre, sizeof(sampleBooks[i].genre), "CNTT");
        sampleBooks[i].year = 2024;
        sampleBooks[i].quantity = 5;
        sampleBooks[i].available = 5;
    }

    cout << "\n===================================================================\n";
    cout << "           DO HIEU NANG 3 CAP CAU TRUC DU LIEU (TUAN 9)            \n";
    cout << "   (Du lieu gia lap trong RAM - khong anh huong du lieu that)      \n";
    cout << "===================================================================\n";

    // ---------------- CAP 1: AVL vs BST ----------------
    AVLNode* avlRoot = nullptr;
    BSTNode* bstRoot = nullptr;

    QueryPerformanceCounter(&t1);
    for (int i = 0; i < N_BOOKS; i++) {
        avlRoot = insertAVL(avlRoot, sampleBooks[i]);
    }
    QueryPerformanceCounter(&t2);
    double avlInsertMs = getElapsedMs(t1, t2, freq);

    QueryPerformanceCounter(&t1);
    for (int i = 0; i < N_BOOKS; i++) {
        bstRoot = insertBSTByIsbn(bstRoot, sampleBooks[i]);
    }
    QueryPerformanceCounter(&t2);
    double bstInsertMs = getElapsedMs(t1, t2, freq);

    long long avlTotalSteps = 0;
    QueryPerformanceCounter(&t1);
    for (int i = 0; i < N_BOOKS; i++) {
        int s = 0;
        searchAVLWithSteps(avlRoot, sampleBooks[i].isbn, s);
        avlTotalSteps += s;
    }
    QueryPerformanceCounter(&t2);
    double avlSearchMs = getElapsedMs(t1, t2, freq);

    long long bstTotalSteps = 0;
    QueryPerformanceCounter(&t1);
    for (int i = 0; i < N_BOOKS; i++) {
        int s = 0;
        searchBSTByIsbnWithSteps(bstRoot, sampleBooks[i].isbn, s);
        bstTotalSteps += s;
    }
    QueryPerformanceCounter(&t2);
    double bstSearchMs = getElapsedMs(t1, t2, freq);

    cout << fixed << setprecision(3);
    cout << "\n[1] AVL TREE vs BST (" << N_BOOKS << " sach, du lieu ISBN tang dan)\n";
    cout << "  - Chen (Insert):  AVL = " << avlInsertMs << " ms | BST = " << bstInsertMs << " ms\n";
    cout << "  - Tim kiem (Search " << N_BOOKS << " lan):\n";
    cout << "      + AVL Tree : TB " << (double)avlTotalSteps / N_BOOKS << " buoc/lan | Tong " << avlSearchMs << " ms\n";
    cout << "      + BST      : TB " << (double)bstTotalSteps / N_BOOKS << " buoc/lan | Tong " << bstSearchMs << " ms\n";

    // ---------------- CAP 2: HASH TABLE vs TIM TUAN TU ----------------
    ReaderHashTable hashTable;
    Reader* sampleReaders = new Reader[N_READERS];
    for (int i = 0; i < N_READERS; i++) {
        sprintf_s(sampleReaders[i].cmnd, sizeof(sampleReaders[i].cmnd), "079200%06d", i + 1);
        sprintf_s(sampleReaders[i].name, sizeof(sampleReaders[i].name), "Doc Gia %d", i + 1);
        strcpy_s(sampleReaders[i].email, sizeof(sampleReaders[i].email), "reader@mail.com");
        strcpy_s(sampleReaders[i].phone, sizeof(sampleReaders[i].phone), "0900000000");
        sampleReaders[i].cardType = i % 2;
        hashTable.insertReader(sampleReaders[i]);
    }

    long long hashTotalSteps = 0;
    QueryPerformanceCounter(&t1);
    for (int i = 0; i < N_QUERIES; i++) {
        int idx = (i * 2) % N_READERS;
        int s = 0;
        hashTable.hashSearchWithSteps(sampleReaders[idx].cmnd, s);
        hashTotalSteps += s;
    }
    QueryPerformanceCounter(&t2);
    double hashSearchMs = getElapsedMs(t1, t2, freq);

    long long seqTotalSteps = 0;
    QueryPerformanceCounter(&t1);
    for (int i = 0; i < N_QUERIES; i++) {
        int idx = (i * 2) % N_READERS;
        int s = 0;
        hashTable.sequentialSearch(sampleReaders[idx].cmnd, s);
        seqTotalSteps += s;
    }
    QueryPerformanceCounter(&t2);
    double seqSearchMs = getElapsedMs(t1, t2, freq);

    cout << "\n[2] HASH TABLE vs TIM TUAN TU (" << N_READERS << " doc gia, " << N_QUERIES << " lan tim)\n";
    cout << "  - Hash Table  : TB " << (double)hashTotalSteps / N_QUERIES << " buoc/lan | Tong " << hashSearchMs << " ms\n";
    cout << "  - Tim tuan tu : TB " << (double)seqTotalSteps / N_QUERIES << " buoc/lan | Tong " << seqSearchMs << " ms\n";

    // ---------------- CAP 3: TRIE vs TIM THUONG ----------------
    BookTrie trie;
    QueryPerformanceCounter(&t1);
    for (int i = 0; i < N_BOOKS; i++) {
        trie.insert(sampleBooks[i].title, sampleBooks[i].isbn);
    }
    QueryPerformanceCounter(&t2);
    double trieBuildMs = getElapsedMs(t1, t2, freq);

    char queries[N_QUERIES][24];
    for (int i = 0; i < N_QUERIES; i++) {
        int idx = (i * 2) % N_BOOKS + 1;
        sprintf_s(queries[i], sizeof(queries[i]), "sach_%05d", idx); // 10 ky tu tien to
    }

    long long trieSteps = 0;
    QueryPerformanceCounter(&t1);
    for (int i = 0; i < N_QUERIES; i++) {
        trie.searchPrefixExists(queries[i]);
        trieSteps += (long long)strlen(queries[i]);
    }
    QueryPerformanceCounter(&t2);
    double trieSearchMs = getElapsedMs(t1, t2, freq);

    long long linearPrefixSteps = 0;
    QueryPerformanceCounter(&t1);
    for (int i = 0; i < N_QUERIES; i++) {
        int s = 0;
        linearPrefixSearchCount(sampleBooks, N_BOOKS, queries[i], s);
        linearPrefixSteps += s;
    }
    QueryPerformanceCounter(&t2);
    double linearSearchMs = getElapsedMs(t1, t2, freq);

    cout << "\n[3] TRIE vs TIM THUONG THEO TIEN TO (" << N_BOOKS << " sach, " << N_QUERIES << " truy van)\n";
    cout << "  - Thoi gian nap Trie: " << trieBuildMs << " ms\n";
    cout << "  - Trie (O(L)) : TB " << (double)trieSteps / N_QUERIES << " buoc ky tu/lan | Tong " << trieSearchMs << " ms\n";
    cout << "  - Tim thuong  : TB " << (double)linearPrefixSteps / N_QUERIES << " sach duyet/lan | Tong " << linearSearchMs << " ms\n";

    cout << "\n================ BANG TOM TAT SO SANH HIEU NANG =================\n";
    cout << left << setw(24) << "Cap CTDL"
        << setw(16) << "Buoc TB"
        << setw(14) << "Thoi gian"
        << "Do phuc tap\n";
    cout << "-------------------------------------------------------------------\n";
    cout << left << setw(24) << "AVL (Search)" << setw(16) << ((double)avlTotalSteps / N_BOOKS) << setw(14) << avlSearchMs << "O(log N)\n";
    cout << left << setw(24) << "BST lech (Search)" << setw(16) << ((double)bstTotalSteps / N_BOOKS) << setw(14) << bstSearchMs << "O(N) worst\n";
    cout << left << setw(24) << "Hash Table (Search)" << setw(16) << ((double)hashTotalSteps / N_QUERIES) << setw(14) << hashSearchMs << "O(1) TB\n";
    cout << left << setw(24) << "Tim tuan tu (Reader)" << setw(16) << ((double)seqTotalSteps / N_QUERIES) << setw(14) << seqSearchMs << "O(N)\n";
    cout << left << setw(24) << "Trie (Prefix)" << setw(16) << ((double)trieSteps / N_QUERIES) << setw(14) << trieSearchMs << "O(L)\n";
    cout << left << setw(24) << "Tim thuong (Prefix)" << setw(16) << ((double)linearPrefixSteps / N_QUERIES) << setw(14) << linearSearchMs << "O(N * L)\n";
    cout << "===================================================================\n";

    freeAVL(avlRoot);
    freeBST(bstRoot);
    delete[] sampleBooks;
    delete[] sampleReaders;
}

static Book makeTestBook(const char* isbn, const char* title, const char* genre, int qty) {
    Book b;
    strcpy_s(b.isbn, sizeof(b.isbn), isbn);
    strcpy_s(b.title, sizeof(b.title), title);
    strcpy_s(b.author, sizeof(b.author), "Tac Gia Test");
    strcpy_s(b.genre, sizeof(b.genre), genre);
    b.year = 2024;
    b.quantity = qty;
    b.available = qty;
    return b;
}

static Reader makeTestReader(const char* cmnd, const char* name) {
    Reader r;
    strcpy_s(r.cmnd, sizeof(r.cmnd), cmnd);
    strcpy_s(r.name, sizeof(r.name), name);
    strcpy_s(r.email, sizeof(r.email), "test@mail.com");
    strcpy_s(r.phone, sizeof(r.phone), "0900000000");
    r.cardType = 0;
    return r;
}

static bool reportTest(const char* name, bool ok, int& passed, int& total) {
    total++;
    if (ok) {
        passed++;
        cout << "  [PASS] " << name << "\n";
    }
    else {
        cout << "  [FAIL] " << name << "\n";
    }
    return ok;
}

void runComprehensiveTests() {
    int passed = 0;
    int total = 0;

    cout << "\n===================================================================\n";
    cout << "          KIEM THU TOAN DIEN (UNIT TEST + INTEGRATION TEST)        \n";
    cout << "===================================================================\n";

    // --- UNIT TEST 1: AVL TREE ---
    {
        AVLNode* root = nullptr;
        root = insertAVL(root, makeTestBook("B01", "Lap trinh C", "CNTT", 5));
        root = insertAVL(root, makeTestBook("B02", "Giai tich", "Toan", 3));
        root = insertAVL(root, makeTestBook("B03", "Cau truc du lieu", "CNTT", 4));
        root = insertAVL(root, makeTestBook("B04", "Toan roi rac", "Toan", 2));
        root = insertAVL(root, makeTestBook("B05", "He dieu hanh", "CNTT", 6));

        bool okInsert = (searchAVL(root, "B03") != nullptr && height(root) <= 3);
        int hBefore = height(root);
        root = insertAVL(root, makeTestBook("B03", "Trung ISBN", "CNTT", 9));
        bool okDup = (height(root) == hBefore && strcmp(searchAVL(root, "B03")->data.title, "Cau truc du lieu") == 0);

        root = deleteAVL(root, "B02");
        bool okDelete = (searchAVL(root, "B02") == nullptr && searchAVL(root, "B04") != nullptr);

        reportTest("Unit Test 1 - AVL Tree (Insert/Rotate/No-Dup/Search/Delete)", okInsert && okDup && okDelete, passed, total);
        freeAVL(root);
    }

    // --- UNIT TEST 2: BST BY TITLE ---
    {
        AVLNode* avl = nullptr;
        avl = insertAVL(avl, makeTestBook("B01", "Zebra Book", "CNTT", 1));
        avl = insertAVL(avl, makeTestBook("B02", "Alpha Book", "CNTT", 1));
        avl = insertAVL(avl, makeTestBook("B03", "Middle Book", "CNTT", 1));
        BSTNode* bst = buildBSTFromAVL(avl);

        ostringstream oss;
        streambuf* oldCout = cout.rdbuf(oss.rdbuf());
        inorderBSTByTitle(bst);
        cout.rdbuf(oldCout);

        string out = oss.str();
        size_t posA = out.find("Alpha Book");
        size_t posM = out.find("Middle Book");
        size_t posZ = out.find("Zebra Book");
        bool okOrder = (posA != string::npos && posM != string::npos && posZ != string::npos && posA < posM && posM < posZ);

        reportTest("Unit Test 2 - BST In danh muc theo ten (A -> Z)", okOrder, passed, total);
        freeBST(bst);
        freeAVL(avl);
    }

    // --- UNIT TEST 3: HASH TABLE ---
    {
        ReaderHashTable ht;
        bool ins1 = ht.insertReader(makeTestReader("079000000001", "An"));
        bool ins2 = ht.insertReader(makeTestReader("079000000010", "Binh"));
        bool insDup = ht.insertReader(makeTestReader("079000000001", "An Trung"));
        int hSteps = 0, sSteps = 0;
        ReaderNode* f1 = ht.hashSearchWithSteps("079000000010", hSteps);
        ReaderNode* f2 = ht.sequentialSearch("079000000010", sSteps);
        bool ok = ins1 && ins2 && !insDup && f1 != nullptr && f2 != nullptr && hSteps <= sSteps;

        reportTest("Unit Test 3 - Hash Table (Separate Chaining / No-Dup / Steps)", ok, passed, total);
    }

    // --- UNIT TEST 4: LOAN & DATE / FINE CONSTRAINTS ---
    {
        bool okDates = isValidDate("2024-02-29") && !isValidDate("2026-02-29") && !isValidDate("2026-02-31") &&
            compareDates("2026-12-01", "2026-12-05") < 0;

        LoanList ll;
        Loan l;
        strcpy_s(l.id, sizeof(l.id), "T_PM01");
        strcpy_s(l.cmnd, sizeof(l.cmnd), "079000000001");
        strcpy_s(l.isbn, sizeof(l.isbn), "B01");
        strcpy_s(l.borrowDate, sizeof(l.borrowDate), "2026-12-01");
        strcpy_s(l.dueDate, sizeof(l.dueDate), "2026-12-05");
        strcpy_s(l.returnDate, sizeof(l.returnDate), "");
        l.returned = false;
        l.fine = 0.0;
        ll.addLoan(l);

        bool okActive = ll.hasActiveLoanForBook("B01") && ll.isReaderBorrowingBook("079000000001", "B01") &&
            ll.countActiveLoansByReader("079000000001") == 1 && ll.hasOverdueLoan("079000000001", "2026-12-09");

        double fine = 0.0;
        char retIsbn[16] = "", retCmnd[16] = "";
        ostringstream oss;
        streambuf* oldCout = cout.rdbuf(oss.rdbuf());
        bool badEarlyRet = ll.returnLoan("T_PM01", "2026-11-30", 5000.0, fine, retIsbn, retCmnd);
        bool okRet = ll.returnLoan("T_PM01", "2026-12-09", 5000.0, fine, retIsbn, retCmnd);
        bool badDupRet = ll.returnLoan("T_PM01", "2026-12-10", 5000.0, fine, retIsbn, retCmnd);
        cout.rdbuf(oldCout);

        bool okFine = !badEarlyRet && okRet && !badDupRet && (fine == 20000.0) && !ll.hasActiveLoanForBook("B01");
        reportTest("Unit Test 4 - LoanList (Kiem tra ngay, qua han, tinh phat)", okDates && okActive && okFine, passed, total);
    }

    // --- UNIT TEST 5: DYNAMIC ARRAY ---
    {
        TransactionArray ta(2);
        for (int i = 0; i < 15; i++) {
            Transaction t;
            t.type = 1;
            sprintf_s(t.loanId, sizeof(t.loanId), "PM%03d", i + 1);
            strcpy_s(t.cmnd, sizeof(t.cmnd), "079000000001");
            strcpy_s(t.isbn, sizeof(t.isbn), "B01");
            strcpy_s(t.date, sizeof(t.date), "2026-12-01");
            t.amount = 0.0;
            ta.addTransaction(t);
        }
        ostringstream oss;
        streambuf* oldCout = cout.rdbuf(oss.rdbuf());
        ta.printTransactions();
        cout.rdbuf(oldCout);
        bool ok = (oss.str().find("[15]") != string::npos && oss.str().find("PM015") != string::npos);
        reportTest("Unit Test 5 - Dynamic Array (TransactionArray resize x2)", ok, passed, total);
    }

    // --- UNIT TEST 6: GRAPH BFS / DFS ---
    {
        AVLNode* avl = nullptr;
        avl = insertAVL(avl, makeTestBook("B01", "C++", "CNTT", 2));
        avl = insertAVL(avl, makeTestBook("B02", "SQL", "CNTT", 2));
        avl = insertAVL(avl, makeTestBook("B03", "Toan", "Toan", 2));
        BookGraph g;
        g.buildFromAVL(avl);

        ostringstream oss;
        streambuf* oldCout = cout.rdbuf(oss.rdbuf());
        g.suggestByBFS("B01", avl, 5);
        g.suggestByDFS("B01", avl, 5);
        cout.rdbuf(oldCout);

        string out = oss.str();
        bool ok = (out.find("[B02]") != string::npos && out.find("[B03]") == string::npos);
        reportTest("Unit Test 6 - Graph (Danh sach ke + BFS/DFS cung the loai)", ok, passed, total);
        freeAVL(avl);
    }

    // --- UNIT TEST 7: TRIE AUTOCOMPLETE ---
    {
        AVLNode* avl = nullptr;
        avl = insertAVL(avl, makeTestBook("B01", "Lap trinh C++", "CNTT", 2));
        avl = insertAVL(avl, makeTestBook("B02", "Lap trinh Python", "CNTT", 2));
        avl = insertAVL(avl, makeTestBook("B03", "Giai tich 1", "Toan", 2));
        BookTrie trie;
        trie.buildFromAVL(avl);

        ostringstream oss;
        streambuf* oldCout = cout.rdbuf(oss.rdbuf());
        trie.autocomplete("lap", avl, 10);
        cout.rdbuf(oldCout);

        string out = oss.str();
        bool ok = trie.searchPrefixExists("lap") && !trie.searchPrefixExists("java") &&
            out.find("[B01]") != string::npos && out.find("[B02]") != string::npos && out.find("[B03]") == string::npos;
        reportTest("Unit Test 7 - Trie (Autocomplete tien to khong phan biet hoa thuong)", ok, passed, total);
        freeAVL(avl);
    }

    // --- INTEGRATION TEST: FULL FLOW + BINARY FILE I/O ---
    {
        const char* fBooks = "_test_books.dat";
        const char* fReaders = "_test_readers.dat";
        const char* fLoans = "_test_loans.dat";
        const char* fTrans = "_test_trans.dat";

        AVLNode* avl = nullptr;
        avl = insertAVL(avl, makeTestBook("IT01", "Lap trinh C++", "CNTT", 2));
        avl = insertAVL(avl, makeTestBook("IT02", "Mang may tinh", "CNTT", 3));
        ReaderHashTable rt;
        rt.insertReader(makeTestReader("079111222333", "Sinh Vien Test"));
        LoanList ll;
        TransactionArray ta;

        AVLNode* bn = searchAVL(avl, "IT01");
        bn->data.available--;
        Loan l;
        strcpy_s(l.id, sizeof(l.id), "INT01");
        strcpy_s(l.cmnd, sizeof(l.cmnd), "079111222333");
        strcpy_s(l.isbn, sizeof(l.isbn), "IT01");
        strcpy_s(l.borrowDate, sizeof(l.borrowDate), "2026-12-01");
        strcpy_s(l.dueDate, sizeof(l.dueDate), "2026-12-05");
        strcpy_s(l.returnDate, sizeof(l.returnDate), "");
        l.returned = false;
        l.fine = 0.0;
        ll.addLoan(l);

        Transaction t1{ 1, "INT01", "079111222333", "IT01", "2026-12-01", 0.0 };
        ta.addTransaction(t1);

        double fine = 0.0;
        char rIsbn[16] = "", rCmnd[16] = "";
        ostringstream ossMute;
        streambuf* oldCout = cout.rdbuf(ossMute.rdbuf());
        bool retOk = ll.returnLoan("INT01", "2026-12-08", 5000.0, fine, rIsbn, rCmnd);
        cout.rdbuf(oldCout);
        if (retOk) bn->data.available++;

        Transaction t2{ 2, "INT01", "079111222333", "IT01", "2026-12-08", 0.0 };
        Transaction t3{ 3, "INT01", "079111222333", "IT01", "2026-12-08", fine };
        ta.addTransaction(t2);
        ta.addTransaction(t3);

        ofstream bf(fBooks, ios::binary);
        saveAVLToFile(avl, bf);
        bf.close();
        rt.saveToFile(fReaders);
        ll.saveToFile(fLoans);
        ta.saveToFile(fTrans);
        freeAVL(avl);

        AVLNode* avl2 = loadAVLFromFile(fBooks, nullptr);
        ReaderHashTable rt2;
        rt2.loadFromFile(fReaders);
        LoanList ll2;
        ll2.loadFromFile(fLoans);
        TransactionArray ta2;
        ta2.loadFromFile(fTrans);
        BookTrie trie2;
        trie2.buildFromAVL(avl2);

        AVLNode* checkBook = searchAVL(avl2, "IT01");
        LoanNode* checkLoan = ll2.searchLoan("INT01");
        ReaderNode* checkReader = rt2.searchReader("079111222333");

        ostringstream ossVerify;
        oldCout = cout.rdbuf(ossVerify.rdbuf());
        ta2.printTransactions();
        trie2.autocomplete("mang", avl2, 5);
        cout.rdbuf(oldCout);
        string verifyOut = ossVerify.str();

        bool okInt = retOk && (fine == 15000.0) && checkBook != nullptr && checkBook->data.available == 2 &&
            checkLoan != nullptr && checkLoan->data.returned && checkLoan->data.fine == 15000.0 &&
            checkReader != nullptr && verifyOut.find("15000") != string::npos && verifyOut.find("[IT02]") != string::npos;

        reportTest("Integration Test - Muon/Tra/Phat -> Luu File -> Load lai + Trie", okInt, passed, total);

        freeAVL(avl2);
        remove(fBooks);
        remove(fReaders);
        remove(fLoans);
        remove(fTrans);
    }

    cout << "-------------------------------------------------------------------\n";
    cout << "KET QUA KIEM THU: " << passed << "/" << total << " tests PASSED!\n";
    cout << "===================================================================\n";
}