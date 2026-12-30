#pragma once
#include "AVL.h"
#include "Reader.h"
#include "Loan.h"

void printTop10BooksAndReaders(AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList);

bool exportTop10ReportToFile(AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList, const char* fileName);

// Đếm lượt mượn theo tháng (YYYY-MM) và theo thể loại sách
void printBorrowStatsByMonthAndGenre(AVLNode* bookRoot, LoanList& loanList);

// Tìm sách liên quan dựa trên lịch sử mượn của các độc giả cùng mượn sách gốc
void suggestRelatedBooksByHistory(const char* targetIsbn, AVLNode* bookRoot, LoanList& loanList, int maxSuggest = 5);