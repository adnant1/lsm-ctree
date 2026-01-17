// Internal SSTable state
struct SSTable {
    FILE* fp;
    char *path;
};

SSTable* sstable_open(const char* filename) {
    if (!filename) {
        return NULL;
    }

    SSTable* sst = NULL;
    FILE* fp = fopen(filename, "rb");
    if (!fp) goto error;

    char* path_copy = strdup(filename);
    if (!path_copy) goto error;

    sst = malloc(sizeof(SSTable));
    if (!sst) goto error;

    sst->fp = fp;
    sst->path = path_copy;
    return sst;

    error:
    if (fp) fclose(fp);
    if (path_copy) free(path_copy);
    if (sst) free(sst);
    return NULL;
}

int sstable_write(const char* filename, const KVRef* items, size count) {
    if (!filename || (!items && count > 0)) {
        return -1;
    }

    FILE* fp = fopen(filename, "wb");
    if (!fp) return -1;

    for (size i = 0; i < count; i++) {
        const KVRef* item = &items[i];

        if (fwrite(&item->key_len, sizeof(u32), 1, fp) != 1) {
            goto error;
        }

        if (fwrite(&item->value_len, sizeof(u32), 1, fp) != 1) {
            goto error;
        }

        if (fwrite(item->key, sizeof(u8), item->key_len, fp) != item->key_len) {
            goto error;
        }

        if (fwrite(item->value, sizeof(u8), item->value_len, fp) != item->value_len) {
            goto error;
        }
    }

    if (fflush(fp) != 0) goto error;
    if (fsync(fileno(fp)) != 0) goto error;
    fclose(fp);
    return 0;

    error:
    fclose(fp);
    unlink(filename);
    return -1;
}


int sstable_get(const SSTable* sst, const u8* key, u8** out_value, u32 key_len, u32* out_value_len) {
    if (!sst || !key || !out_value || !out_value_len) {
        return -1;
    }

    FILE* fp = sst->fp;
    if (fseek(fp, 0, SEEK_SET) != 0) {
        return -1;
    }

    u8* key_buf = NULL;
    u8* value_buf = NULL;

    while (1) {
        u32 record_key_len;
        u32 record_value_len;

        if (fread(&record_key_len, sizeof(u32), 1, fp) != 1) {
            break;
        }

        if (fread(&record_value_len, sizeof(u32), 1, fp) != 1) {
            break;
        }

        key_buf = malloc(record_key_len);
        if (!key_buf) goto error;

        if (fread(key_buf, sizeof(u8), record_key_len, fp) != record_key_len) {
            goto error;
        }

        if (record_key_len == key_len && memcmp(key_buf, key, key_len) == 0) {
            value_buf = malloc(record_value_len);
            if (!value_buf) goto error;

            if (fread(value_buf, sizeof(u8), record_value_len, fp) != record_value_len) {
                goto error;
            }

            *out_value = value_buf;
            *out_value_len = record_value_len;

            free(key_buf);
            return 0;
        } else {
            if (fseek(fp, record_value_len, SEEK_CUR) != 0) {
                goto error;
            }
        }

        free(key_buf);
        key_buf = NULL;
    }

    if (key_buf) free(key_buf);
    return -1;

    error:
    if (key_buf) free(key_buf);
    if (value_buf) free(value_buf);
    return -1;
}

void sstable_close(SSTable* sst) {
    if (!sst) return;

    fclose(sst->fp);
    free(sst->path);
    free(sst);
}