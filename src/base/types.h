#include "base.h"

// A key-value record used across WAL, MemTable, and SSTables
typedef struct {
    u32 key_len;
    u32 value_len;

    const u8* key;
    const u8* value;
} Record;

// Borrowed view to a key-value pair, used in memtable.c
typedef struct {
    const u8* key;
    u32 key_len;

    const u8* value;
    u32 value_len;
} KVRef;