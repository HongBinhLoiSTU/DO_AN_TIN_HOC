#pragma once
#include "AVL.h"
#include "Reader.h"
#include "Loan.h"

void printTop10BooksAndReaders(AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList);


//////////////////////////////////////
bool exportTop10ReportToFile(AVLNode* bookRoot, ReaderHashTable& readerTable, LoanList& loanList, const char* fileName);
//////////////////////////////////////