#include "../base/base.h"

// A key-value record used across WAL, MemTable, and SSTables

// Key and value buffers are owned by the caller unless stated otherwise
// Record does not allocate memory by itself

typedef struct {
    u32 key_len;
    u32 value_len;

    const u8* key;
    const u8* value;
} Record;

// Serialize a Record into a byte buffer
int record_serialize(const Record* rec, u8* out_buf, size buf_size);

// Deserialize a Record from a byte buffer
int record_deserialize(Record* rec, const u8* in_buf, size buf_size);