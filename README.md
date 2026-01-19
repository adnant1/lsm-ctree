# LSM-Tree Key-Value Store

An **LSM-tree key–value store** written in C. Implements **storage-engine fundamentals** like durability, write buffering, and immutable on-disk data structures.

---

## Architecture

**Write path**:

1. Append writes to a **Write-Ahead Log (WAL)** for durability
2. Insert into an in-memory **memtable**
3. When the memtable exceeds its size limit, flush it to an immutable **SSTable** on disk

**Read path**:

1. Check the memtable (newest data)
2. Check SSTables from newest to oldest

Newest data always wins.

---

## How to Run

This project uses a **unity build**.

From the project root:

```
gcc src/main.c
./a.out
```

A simple CLI supports:

```
put <key> <value>
get <key>
exit
```
