#include "base/base.h"
#include "record/record.h"
#include "wal/wal.h"
#include "memtable/memtable.h"
#include "sstable/sstable.h"
#include "db/db.h"

#include "record/record.c"
#include "wal/wal.c"
#include "memtable/memtable.c"
#include "sstable/sstable.c"
#include "db/db.c"

int main() {
    DB *db = db_open("./data");

    char line[256];

    while (1) {
        printf("db> ");
        if (!fgets(line, sizeof(line), stdin)) {
            break;
        }

        // TODO: simple command parsing here

        if (strncmp(line, "exit", 4) == 0) {
            break;
        }
    }

    db_close(db);
    return 0;
}