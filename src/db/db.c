static const u64 DEFAULT_MEMTABLE_BYTES = 1024 * 1024; // 1 MB

// Internal database implementation

struct DB {
    WAL* wal;
    MemTable* memtable;

    SSTable** sstables;
    size sstable_count;

    char* path;
};

static int db_register_sstable(DB* db, SSTable* sst);
static int db_next_sstable_path(DB* db, char* out, size out_size);
static int db_flush_memtable(DB* db);

DB* db_open(const char* path) {
    if (!path) {
        return NULL;
    }

    mkdir(path, 0755);

    DB* db = NULL;
    WAL* wal = NULL;
    MemTable* mt = NULL;
    SSTable** sstables = NULL;

    char wal_path[256];
    snprintf(wal_path, sizeof(wal_path), "%s/wal.log", path);

    wal = wal_open(wal_path);
    if (!wal) goto error;

    mt = memtable_create(DEFAULT_MEMTABLE_BYTES);
    if (!mt) goto error;

    db = malloc(sizeof(DB));
    if (!db) goto error;

    db->wal = wal;
    db->memtable = mt;
    db->sstables = sstables;
    db->sstable_count = 0;
    db->path = strdup(path);

    return db;

    error:
    if (mt) memtable_destroy(mt);
    if (wal) wal_close(wal);
    if (db) free(db->path);
    if (db) free(db);
    return NULL;
}

int db_put(DB* db, const u8* key, const u8* value, u32 key_len, u32 value_len) {
    if (!db || !key || !value) {
        return -1;
    }

    Record rec = {
        .key_len = key_len,
        .value_len = value_len,
        .key = key,
        .value = value
    };

    if (wal_append(db->wal, &rec) != 0) {
        return -1;
    }

    if (memtable_put(db->memtable, key, value, key_len, value_len) != 0) {
        return -1;
    }

    if (memtable_full(db->memtable)) {
        return db_flush_memtable(db);
    }

    return 0;
}

int db_get(DB* db, const u8* key, u8** out_value, u32 key_len, u32* out_value_len) {
    if (!db || !key || !out_value || !out_value_len) {
        return -1;
    }

    const u8* mt_value = NULL;
    u32 mt_value_len = 0;

    if (memtable_get(db->memtable, key, &mt_value, key_len, &mt_value_len) == 0) {
        u8* copy = malloc(mt_value_len);
        if (!copy) return -1;

        memcpy(copy, mt_value, mt_value_len);
        *out_value = copy;
        *out_value_len = mt_value_len;
        return 0;
    }

    for (size i = db->sstable_count; i-- > 0; ) {
        if (sstable_get(db->sstables[i], key, out_value, key_len, out_value_len) == 0) {
            return 0;
        }
    }

    return -1;
}

void db_close(DB* db) {
    if (!db) return;

    wal_close(db->wal);
    memtable_destroy(db->memtable);

    for (size i = 0; i < db->sstable_count; i++) {
        sstable_close(db->sstables[i]);
    }

    free(db->sstables);
    free(db->path);
    free(db);
}

static int db_register_sstable(DB* db, SSTable* sst) {
    if (!db || !sst) {
        return -1;
    }

    SSTable** new_sstables = realloc(db->sstables, sizeof(SSTable*) * (db->sstable_count + 1));
    if (!new_sstables) {
        return -1;
    }

    db->sstables = new_sstables;
    db->sstables[db->sstable_count] = sst;
    db->sstable_count += 1;

    return 0;
}

static int db_next_sstable_path(DB* db, char* out, size out_size) {
    if (!db || !out || out_size == 0) {
        return -1;
    }

    snprintf(out, out_size, "%s/sst_%zu.sst", db->path, db->sstable_count);
    return 0;
}

static int db_flush_memtable(DB* db) {
    if (!db) {
        return -1;
    }

    KVList kvlist = {0};

    if (memtable_to_sorted_kvlist(db->memtable, &kvlist) != 0) {
        return -1;
    }

    if (kvlist.count == 0) {
        free(kvlist.items);
        return 0;
    }

    char sst_path[256];
    if (db_next_sstable_path(db, sst_path, sizeof(sst_path)) != 0) {
        free(kvlist.items);
        return -1;
    }

    if (sstable_write(sst_path, kvlist.items, kvlist.count) != 0) {
        free(kvlist.items);
        return -1;
    }

    SSTable* sst = sstable_open(sst_path);
    if (!sst) {
        unlink(sst_path);
        free(kvlist.items);
        return -1;
    }

    if (db_register_sstable(db, sst) != 0) {
        sstable_close(sst);
        unlink(sst_path);
        free(kvlist.items);
        return -1;
    }

    memtable_clear(db->memtable);

    free(kvlist.items);
    return 0;
}