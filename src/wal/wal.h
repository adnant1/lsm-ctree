#include "../base/base.h"

// Write-Ahead Log handle

// WAL is append only
// WAL must be flushed before returning success

typedef struct WAL WAL;

// Open or create a WAL file
WAL* wal_open(const char* filename);

// Append a record to the WAL
int wal_append(WAL* wal, const Record* rec);

// Replay WAL entries
int wal_replay(WAL *wal);

// Close the WAL file and free resources
void wal_close(WAL* wal);