#include "../base/base.h"

// Immutable sorted on-disk table

typedef struct SSTable SSTable;

// Create a new SSTable from sorted records
int sstable_create(const char* filename, const Record* recs, size count);

// Search for a record by key
int sstable_get(const SSTable* sst, const u8* key, u32 key_size);