#include "../base/base.h"

// Database handle coordinating WAL, MemTable, and SSTables

typedef struct DB DB;

// Open or create a database at the specified path
DB* db_open(const char* path);

int db_put(DB* db, const char* key, const char* value);
int db_get(DB* db, const char* key);

void db_close(DB* db);
