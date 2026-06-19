#pragma once

#include "stdafx.h"

namespace db {
// TODO: reference any additional headers you need in STDAFX.H
// and not in this file

using uint = unsigned int;
/***********************************************************************************************************/
struct dbTableRow {
  uint column0; // unique id column
  std::string column1;
  long column2;
  std::string column3;
  //Add a deleted column to track deleted records. Makes undelete possible and speeds up the delete operation.
  //We need to monitor data fragmentation and rebuild the table if there are too many deleted rows.
  bool deleted = 0; 
};

typedef std::vector<dbTableRow> dbTableType;
typedef std::vector<uint64_t> intVector;

using idxHash = std::unordered_multimap<std::string, uint64_t>;
using strIntHashPair = std::pair< std::string, uint64_t>;

class dbTableClass {
private:
  uint64_t rowCount = 0;
  uint64_t allocSize = 10000;
  uint64_t deletedRowsCount = 0;
  uint64_t freeRows = allocSize;

  int strColSubLenMin = 4;
  int strColSubLenMax = 20;

  idxHash col0Hash;
  idxHash col1Hash;
  idxHash col2Hash;
  idxHash col3Hash;

  dbTableType tableData;

  void dbTableExtend();

  void addIntToIndex(idxHash* indexHash, std::string key, uint64_t value);

  void addStrToIndex(idxHash* indexHash, std::string key, uint64_t idx);

  dbTableType searchHash(idxHash* indexHash, std::string key);

public:
  dbTableClass();

  void insertRow(dbTableRow tabRow);

  void deleteRow(std::string colName, std::string keyWord);

  dbTableType selectRows(std::string colName, std::string keyWord);

  void confess();

  void printTabContents();

  void dumpHash();
}; //dbTableClass
void insertDummyData(dbTableClass* table, std::string prefix, uint numRows);

void dumpCursor(dbTableType table);

void runTests();
}; //db
