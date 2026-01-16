// Internal WAL state
struct WAL {
    FILE* fp;
};

WAL* wal_open(const char* path) {
    WAL* wal = NULL;
    FILE* fp = NULL;

    fp = fopen(path, "ab");
    if (!fp) goto error;

    wal = malloc(sizeof(WAL));
    if (!wal) goto error;

    wal->fp = fp;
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

int wal_replay(WAL *wal) {
    (void)wal;

    return 0;
}

void wal_close(WAL* wal) {
    if (!wal) return;

    fflush(wal->fp);
    fsync(fileno(wal->fp));
    fclose(wal->fp);

    free(wal);
}