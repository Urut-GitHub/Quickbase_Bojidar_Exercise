#include "stdafx.h"
#include "dbTableClass.h"
#include <algorithm>
#include <chrono>
#include <assert.h>

using namespace db;

void dbTableClass::dbTableExtend() {
  tableData.reserve(allocSize);
  this->freeRows = this->freeRows + allocSize;
}

void dbTableClass::addIntToIndex(idxHash* indexHash, std::string key, uint64_t value) {
  indexHash->emplace(strIntHashPair{ key, value });
}

void dbTableClass::addStrToIndex(idxHash* indexHash, std::string key, uint64_t idx) {
  //Since we want to implement full partial search (LIKE %x%) the cost of a suffix tree will be very high, this aproach needs carefull consideration.
  //As a simpler alternative we can hash only partial substrings in given range for the purposes of this demo.
  size_t valLen = key.length();
  std::string subStr;

  addIntToIndex(indexHash, key, idx);

  for (int i = this->strColSubLenMin; ((i < this->strColSubLenMax) && (i < valLen)); i++) {
    for (int j = 0; j < valLen - i + 1; j++) {
      subStr = key.substr(j, i);
      addIntToIndex(indexHash, subStr, idx);
    }
  }
}

dbTableType dbTableClass::searchHash(idxHash* indexHash, std::string key) {
  dbTableType resSet;

  std::cout << "Look for: [" << key << "] in hash." << std::endl;

  auto range = indexHash->equal_range(key);

  for (auto idx = range.first; idx != range.second; ++idx) {
    if (!tableData[idx->second].deleted) {
      resSet.push_back(tableData[idx->second]);
    }
  }

  return resSet;
}

dbTableClass::dbTableClass() {
  dbTableExtend();
  col0Hash.max_load_factor(100);
  col2Hash.max_load_factor(100);
}

void dbTableClass::insertRow(dbTableRow tabRow) {
  if (!freeRows) {
    dbTableExtend();
  }

  tableData.emplace_back(tabRow);

  //std::cout << "-------------- Build Indexes Start --------------" << std::endl;

  addIntToIndex(&col0Hash, std::to_string(tabRow.column0), (tableData.size() - 1));
  addIntToIndex(&col2Hash, std::to_string(tabRow.column2), (tableData.size() - 1));

  addStrToIndex(&col1Hash, tabRow.column1, (tableData.size() - 1));
  addStrToIndex(&col3Hash, tabRow.column3, (tableData.size() - 1));

  //std::cout << "-------------- Build Indexes End --------------" << std::endl;

  this->freeRows--;
  this->rowCount++;
}

void dbTableClass::deleteRow(std::string colName, std::string keyWord) {
  dbTableType resSet;

  resSet = selectRows(colName, keyWord);

  std::cout << "-------------- Slect Results Start --------------" << std::endl;
  dumpCursor(resSet);
  std::cout << "-------------- Slect Results End --------------" << std::endl;

  for (auto rec : resSet) {
    tableData[rec.column0].deleted = true;
  }

  this->deletedRowsCount = this->deletedRowsCount + resSet.size();
  //Implement defragmentation monitoring and table data rebuild.
}

dbTableType dbTableClass::selectRows(std::string colName, std::string keyWord) {
  dbTableType resSet;

  if (colName == "column0") {
    resSet = searchHash(&col0Hash, keyWord);
  }
  else if (colName == "column1") {
    if ((keyWord.length() > strColSubLenMin) || (keyWord.length() < strColSubLenMax)) {
      std::cout << "Search Str in Hash!" << std::endl;
      resSet = searchHash(&col1Hash, keyWord);
    }
    else {
      std::cout << "Full table Scan!" << std::endl;
      for (auto rec : tableData) {
        if (!rec.deleted && rec.column1.find(keyWord)) {
          resSet.push_back(rec);
        }
      }
    }
  }
  else if (colName == "column2") {
    resSet = searchHash(&col2Hash, keyWord);
  }
  else if (colName == "column3") {
    if ((keyWord.length() < strColSubLenMin) || (keyWord.length() > strColSubLenMax)) {
      resSet = searchHash(&col3Hash, keyWord);
    }
    else {
      for (auto rec : tableData) {
        if (rec.deleted && rec.column3.find(keyWord)) {
          resSet.push_back(rec);
        }
      }
    }
  }
  else if (colName == "deleted") {
    bool wanted = (keyWord == "true");
    std::copy_if(tableData.begin(), tableData.end(), std::back_inserter(resSet), [&wanted](dbTableRow rec) {
      return (rec.deleted == wanted);
      }
    );
  }
  else {
    std::cout << "Unknown Column Name! Shame on you!" << std::endl;
  }

  return resSet;
}

void dbTableClass::confess() {
  std::cout << "My rowCount is: [" << this->rowCount << "]" << std::endl;
  std::cout << "My allocSize is: [" << this->allocSize << "]" << std::endl;
  std::cout << "My deletedRowsCount is: [" << this->deletedRowsCount << "]" << std::endl;
  std::cout << "My freeRows is: [" << this->freeRows << "]" << std::endl;

  std::cout << "My column0 index bucket count is: [" << col0Hash.bucket_count() << "] Size:[" << col0Hash.size() << "]" << std::endl;
  std::cout << "My column1 index bucket count is: [" << col1Hash.bucket_count() << "] Size:[" << col1Hash.size() << "]" << std::endl;
  std::cout << "My column2 index bucket count is: [" << col2Hash.bucket_count() << "] Size:[" << col2Hash.size() << "]" << std::endl;
  std::cout << "My column3 index bucket count is: [" << col3Hash.bucket_count() << "] Size:[" << col3Hash.size() << "]" << std::endl;
}

void dbTableClass::printTabContents() {
  for (auto rec : tableData) {
    std::cout
      << "Col0: [" << rec.column0
      << "] Col1: [" << rec.column1
      << "] Col2: [" << rec.column2
      << "] Col3: [" << rec.column3
      << "] deleted: [" << rec.deleted
      << "]"
      << std::endl;
  }
}

void db::insertDummyData(dbTableClass* table, std::string prefix, uint numRows) {
  for (uint i = 0; i < numRows; i++) {
    table->insertRow({ i, prefix + std::to_string(i), (long)(i % 100), std::to_string(i) + prefix, false });
  }
}

void db::dumpCursor(dbTableType table) {
  std::cout << "------- Cursor Content Start: -------" << std::endl;
  for (auto rec : table) {
    std::cout
      << "Col0: [" << rec.column0
      << "] Col1: [" << rec.column1
      << "] Col2: [" << rec.column2
      << "] Col3: [" << rec.column3
      << "] deleted: [" << rec.deleted
      << "]"
      << std::endl;
  }
  std::cout << "------- Cursor Content End -------" << std::endl;
}

void db::runTests() {
  using namespace std::chrono;
  int testRecCount = 100000;

  double searchStrTest, searchIntTest, popTestDataTest;

  dbTableClass myTable;
  dbTableType  resCursor;

  std::cout << "Tests Start." << std::endl;

  std::cout << "Populate [" << testRecCount << "] records in the test table." << std::endl;

  auto startTime = steady_clock::now();
  insertDummyData(&myTable, "testdata", testRecCount);
  popTestDataTest = double((steady_clock::now() - startTime).count()) * steady_clock::period::num / steady_clock::period::den;

  //myTable.printTabContents();

  std::cout << "Search for Int." << std::endl;
  startTime = steady_clock::now();
  resCursor = myTable.selectRows("column0", "2");
  searchIntTest = double((steady_clock::now() - startTime).count()) * steady_clock::period::num / steady_clock::period::den;

  std::cout << "Search for Str." << std::endl;
  startTime = steady_clock::now();
  resCursor = myTable.selectRows("column1", "data5");
  searchStrTest = double((steady_clock::now() - startTime).count()) * steady_clock::period::num / steady_clock::period::den;

  std::cout << "Tests End." << std::endl;

  std::cout << "Speed Tests Results." << std::endl;

  std::cout << "Populate Test Data [" << popTestDataTest << "]" << std::endl;

  std::cout << "Search For Int     [" << searchIntTest << "]" << std::endl;

  std::cout << "Search For String  [" << searchStrTest << "]" << std::endl;

  std::cout << "Speed Tests Results End." << std::endl;

  std::cout << "Functional Tests Start." << std::endl;

  std::cout << "Select single row." << std::endl;
  resCursor = myTable.selectRows("column0", "10");
  assert(resCursor.size() == 1);
  std::cout << "Select single row. Pass" << std::endl;

  std::cout << "Delete row." << std::endl;
  myTable.deleteRow("column0", "10");
  resCursor = myTable.selectRows("column0", "10");
  assert(resCursor.size() == 0);
  std::cout << "Delete row. Pass" << std::endl;

  std::cout << "Select multiple rows." << std::endl;
  resCursor = myTable.selectRows("column2", "10");
  assert(resCursor.size() == 999);
  std::cout << "Select multiple rows. Pass. " << std::endl;

  std::cout << "Functional Tests End." << std::endl;
}

/***********************************************************************************************************/