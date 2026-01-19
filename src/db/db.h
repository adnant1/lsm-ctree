#include "../base/base.h"

// Database handle coordinating WAL, MemTable, and SSTables

typedef struct DB DB;

// Open or create a database at the specified path
DB* db_open(const char* path);

int db_put(DB* db, const u8* key, const u8* value, u32 key_len, u32 value_len);
int db_get(DB* db, const u8* key, u8** out_value, u32 key_len, u32* out_value_len);

void db_close(DB* db);
