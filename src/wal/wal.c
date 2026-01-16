// Internal WAL state
struct WAL {
    FILE* fp;
    char* path;
};

WAL* wal_open(const char* path) {
    WAL* wal = NULL;
    FILE* fp = NULL;

    fp = fopen(path, "ab");
    if (!fp) goto error;

    char* path_copy = strdup(path);
    if (!path_copy) goto error;

    wal = malloc(sizeof(WAL));
    if (!wal) goto error;

    wal->fp = fp;
    wal->path = path_copy;
    return wal;

    error:
    if (fp) fclose(fp);
    if (wal) free(wal);
    return NULL;
}

int wal_append(WAL* wal, const Record* rec) {
    if (!wal || !rec) {
        return -1;
    }

    if (fwrite(&rec->key_len, sizeof(u32), 1, wal->fp) != 1) {
        return -1;
    }

    if (fwrite(&rec->value_len, sizeof(u32), 1, wal->fp) != 1) {
        return -1;
    }

    if (fwrite(rec->key, sizeof(u8), rec->key_len, wal->fp) != rec->key_len) {
        return -1;
    }

    if (fwrite(rec->value, sizeof(u8), rec->value_len, wal->fp) != rec->value_len) {
        return -1;
    }

    if (fflush(wal->fp) != 0) {
        return -1;
    }

    if (fsync(fileno(wal->fp)) != 0) {
        return -1;
    }

    return 0;
}

int wal_replay(WAL *wal, wal_replay_fn fn, void* ctx) {
    if (!wal || !fn) {
        return -1;
    }

    fflush(wal->fp);
    fsync(fileno(wal->fp));

    FILE* fp = fopen(wal->path, "rb");
    if (!fp) {
        return -1;
    }
    
    u8* key_buf = NULL;
    u8* value_buf = NULL;

    while (1) {
        u32 key_len;
        u32 value_len;

        if (fread(&key_len, sizeof(u32), 1, fp) != 1) {
            if (feof(fp)) {
                break; // End of file
            }
            
            goto error;
        }


        if (fread(&value_len, sizeof(u32), 1, fp) != 1) {
            goto error;
        }

        key_buf = malloc(key_len);
        if (!key_buf) goto error;

        if (fread(key_buf, sizeof(u8), key_len, fp) != key_len) {
            goto error;
        }

        value_buf = malloc(value_len);
        if (!value_buf) goto error;

        if (fread(value_buf, sizeof(u8), value_len, fp) != value_len) {
            goto error;
        }

        // Construct record
        Record rec = {
            .key_len = key_len,
            .value_len = value_len,
            .key = key_buf,
            .value = value_buf
        };

        if (fn(&rec, ctx) != 0) {
            goto error;
        }

        free(key_buf);
        free(value_buf);
        key_buf = NULL;
        value_buf = NULL;
    }

    fclose(fp);
    return 0;

    error:
    if (key_buf) free(key_buf);
    if (value_buf) free(value_buf);
    fclose(fp);
    return -1;
}

void wal_close(WAL* wal) {
    if (!wal) return;

    fflush(wal->fp);
    fsync(fileno(wal->fp));
    fclose(wal->fp);

    free(wal);
}