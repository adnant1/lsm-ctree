static const size MEMTABLE_BUCKET_COUNT = 1024;

// Internal MemTable structure
typedef struct Entry {
    u8* key;
    u32 key_len;

    u8* value;
    u32 value_len;

    struct Entry* next;
} Entry;

struct MemTable {
    size max_bytes;
    size used_bytes;

    size bucket_count;
    Entry** buckets;
};

typedef struct {
    KVRef* items;
    size count;
} KVList;

static u32 hash_bytes(const u8* data, u32 len);
static void memtable_insert(MemTable* mt, Entry* entry);
static int kvref_cmp(const void* a, const void* b);
static int memtable_to_sorted_kvlist(const MemTable* mt, KVList* out);

MemTable* memtable_create(size max_bytes) {
    MemTable* mt = NULL;
    Entry** buckets = NULL;

    mt = malloc(sizeof(MemTable));
    if (!mt) return NULL;

    mt->max_bytes = max_bytes;
    mt->used_bytes = 0;
    mt->bucket_count = MEMTABLE_BUCKET_COUNT;

    buckets = calloc(mt->bucket_count, sizeof(Entry*));
    if (!buckets) {
        free(mt);
        return NULL;
    }

    mt->buckets = buckets;
    return mt;
}

int memtable_put(MemTable* mt, const u8* key, const u8* value, u32 key_len, u32 value_len) {
    if (!mt || !key || !value) {
        return -1;
    }

    u32 key_hash = hash_bytes(key, key_len);
    u32 idx = key_hash % mt->bucket_count;

    Entry* curr = mt->buckets[idx];
    while (curr) {
        if (curr->key_len == key_len && memcmp(curr->key, key, key_len) == 0) {
            u8* new_value = malloc(value_len);
            if (!new_value) return -1;

            u32 old_value_len = curr->value_len;

            memcpy(new_value, value, value_len);
            free(curr->value);
            curr->value = new_value;
            curr->value_len = value_len;

            mt->used_bytes -= old_value_len;
            mt->used_bytes += value_len;

            return 0;
        }

        curr = curr->next;
    }

    Entry* new_entry = NULL;
    u8* key_copy = NULL;
    u8* value_copy = NULL;

    new_entry = malloc(sizeof(Entry));
    if (!new_entry) goto error;

    key_copy = malloc(key_len);
    if (!key_copy) goto error;

    memcpy(key_copy, key, key_len);

    value_copy = malloc(value_len);
    if (!value_copy) goto error;

    memcpy(value_copy, value, value_len);
    
    new_entry->key = key_copy;
    new_entry->key_len = key_len;
    new_entry->value = value_copy;
    new_entry->value_len = value_len;
    new_entry->next = NULL;

    memtable_insert(mt, new_entry);
    mt->used_bytes += key_len + value_len;
    return 0;

    error:
    if (key_copy) free(key_copy);
    if (value_copy) free(value_copy);
    if (new_entry) free(new_entry);
    return -1;
}
    
int memtable_get(MemTable *mt, const u8* key, const u8** out_value, u32 key_len, u32* out_value_len) {
    if (!mt || !key || !out_value || !out_value_len) {
        return -1;
    }

    u32 hash_key = hash_bytes(key, key_len);
    u32 idx = hash_key % mt->bucket_count;
    
    Entry* curr = mt->buckets[idx];
    while (curr) {
        if (curr->key_len == key_len && memcmp(curr->key, key, key_len) == 0) {
            *out_value = curr->value;
            *out_value_len = curr->value_len;
            return 0;
        }

        curr = curr->next;
    }

    return -1;
}

b32 memtable_full(const MemTable* mt) {
    if (!mt) {
        return 0;
    }
    
    return (mt->used_bytes >= mt->max_bytes) ? 1 : 0;
}

void memtable_clear(MemTable* mt) {
    if (!mt) {
        return;
    }

    for (size i = 0; i < mt->bucket_count; i++) {
        Entry* curr = mt->buckets[i];
        while (curr) {
            Entry* next = curr->next;
            free(curr->key);
            free(curr->value);
            free(curr);
            curr = next;
        }
        mt->buckets[i] = NULL;
    }

    mt->used_bytes = 0;
}

void memtable_destroy(MemTable* mt) {
    if (!mt) return;

    for (size i = 0; i < mt->bucket_count; i++) {
        Entry* curr = mt->buckets[i];
        while (curr) {
            Entry* next = curr->next;
            free(curr->key);
            free(curr->value);
            free(curr);
            curr = next;
        }
    }

    free(mt->buckets);
    free(mt);
}

static u32 hash_bytes(const u8* data, u32 len) {
    u32 hash = 0;
    for (u32 i = 0; i < len; i++) {
        hash = hash * 31 + data[i];
    }

    return hash;
}

static void memtable_insert(MemTable* mt, Entry* entry) {
    u32 hash_key = hash_bytes(entry->key, entry->key_len);
    u32 idx = hash_key % mt->bucket_count;

    entry->next = mt->buckets[idx];
    mt->buckets[idx] = entry;
}

static int kvref_cmp(const void* a, const void* b) {
    const KVRef* ka = (const KVRef*)a;
    const KVRef* kb = (const KVRef*)b;

    u32 min_len = (ka->key_len < kb->key_len) ? ka->key_len : kb->key_len;
    int cmp = memcmp(ka->key, kb->key, min_len);
    if (cmp != 0) {
        return cmp;
    }

    if (ka->key_len < kb->key_len) return -1;
    if (ka->key_len > kb->key_len) return 1;

    return 0;
}

static int memtable_to_sorted_kvlist(const MemTable* mt, KVList* out) {
    if (!mt || !out) {
        return -1;
    }

    out->items = NULL;
    out->count = 0;

    size total_count = 0;
    for (size i = 0; i < mt->bucket_count; i++) {
        Entry* curr = mt->buckets[i];
        while (curr) {
            total_count++;
            curr = curr->next;
        }
    }

    if (total_count == 0) {
        return 0;
    }

    out->items = malloc(sizeof(KVRef) * total_count);
    if (!out->items) goto error;

    size idx = 0;
    for (size i = 0; i < mt->bucket_count; i++) {
        Entry* curr = mt->buckets[i];
        while (curr) {
            out->items[idx].key = curr->key;
            out->items[idx].key_len = curr->key_len;
            out->items[idx].value = curr->value;
            out->items[idx].value_len = curr->value_len;

            idx++;
            curr = curr->next;
        }
    }

    qsort(out->items, total_count, sizeof(KVRef), kvref_cmp);
    out->count = total_count;
    return 0;

    error:
    free(out->items);
    out->items = NULL;
    out->count = 0;
    return -1;
}