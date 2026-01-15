#include "../base/base.h"

// In-memory write buffer

// Stores latest value per key
// Size-bounded

typedef struct MemTable MemTable;

// Create a new MemTable with given size limit
MemTable* memtable_create(size max_size);

// Insert or update a record in the MemTable
int memtable_put(MemTable* mt, const Record* rec);

// Lookup record by key
int memtable_get(MemTable *mt, const u8* key, u32 key_size);

void memtable_clear(MemTable* mt);
void memtable_destroy(MemTable* mt);