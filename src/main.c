#include "base/base.h"
#include "base/types.h"
#include "wal/wal.h"
#include "memtable/memtable.h"
#include "sstable/sstable.h"
#include "db/db.h"

#include "wal/wal.c"
#include "memtable/memtable.c"
#include "sstable/sstable.c"
#include "db/db.c"

int main() {
    DB *db = db_open("./data");
    if (!db) {
        fprintf(stderr, "Failed to open database\n");
        return 1;
    }

    while (1) {
        char line[512];
        printf("db> ");
        if (!fgets(line, sizeof(line), stdin)) {
            break;
        }

        char* cmd = strtok(line, " \n");
        if (!cmd) continue;

        if (strcmp(cmd, "put") == 0) {
            char* key = strtok(NULL, " \n");
            char* value = strtok(NULL, " \n");
            if (!key || !value) {
                printf("Usage: put <key> <value>\n");
                continue;
            }

            if (db_put(db, (u8*)key, (u8*)value, strlen(key), strlen(value)) != 0) {
                printf("Failed to put key-value pair\n");
            } else {
                printf("OK\n");
            }
        } else if (strcmp(cmd, "get") == 0) {
            char* key = strtok(NULL, " \n");
            if (!key) {
                printf("Usage: get <key>\n");
                continue;
            }

            u8* value = NULL;
            u32 value_len = 0;
            if (db_get(db, (u8*)key, &value, strlen(key), &value_len) != 0) {
                printf("Key not found\n");
            } else {
                printf("Value: %.*s\n", value_len, value);
                free(value);
            }
        } else if (strcmp(cmd, "exit") == 0) {
            break;
        } else {
            printf("Unknown command: %s\n", cmd);
        }
    }

    db_close(db);
    return 0;
}