#include "../base/base.h"

// In-memory write buffer

// Stores latest value per key
// Size-bounded

typedef struct MemTable MemTable;

// Create a new MemTable with given size limit
MemTable* memtable_create(size max_bytes);

// Insert or update a record in the MemTable
int memtable_put(MemTable* mt, const u8* key, const u8* value, u32 key_len, u32 value_len);
    
// Lookup record by key
int memtable_get(MemTable *mt, const u8* key, const u8** out_value, u32 key_len, u32* out_value_len);

b32 memtable_full(const MemTable* mt);
void memtable_clear(MemTable* mt);
void memtable_destroy(MemTable* mt);