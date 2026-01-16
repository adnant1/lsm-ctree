#include "../base/base.h"

// Write-Ahead Log handle

// WAL is append only
// WAL must be flushed before returning success

typedef struct WAL WAL;

// Callback for WAL replay
typedef int (*wal_replay_fn)(const Record* rec, void* ctx);

// Open or create a WAL file
WAL* wal_open(const char* filename);

// Append a record to the WAL
int wal_append(WAL* wal, const Record* rec);

// Replay WAL entries
int wal_replay(WAL *wal, wal_replay_fn fn, void* ctx);

// Close the WAL file and free resources
void wal_close(WAL* wal);