#include "../base/base.h"

// Immutable sorted on-disk table

typedef struct SSTable SSTable;

// Create a new SSTable from a sorted list of key-value pairs
int sstable_write(const char* filename, const KVRef* items, size count);

// Open an existing SSTable for reading
SSTable* sstable_open(const char* filename);

// Search for a record by key
int sstable_get(const SSTable* sst, const u8* key, u8** out_value, u32 key_len, u32* out_value_len);

// Close the SSTable and free resources
void sstable_close(SSTable* sst);