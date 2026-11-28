# ECE 361 Homework 9: ht, a hash table that counts keys

Tanner Robison, Fall 2026.

`ht` is a hash table with separate chaining that counts how many times each key was added. Each
table is an opaque `ht_t`: an array of buckets, where each bucket is a linked list of the
different keys that landed in it, and each node holds a key and its count. A key's bucket is
`key % nbuckets`. A new key goes at the front of its chain. Nothing is global.

## Build and test

```sh
make             # builds ht.o and the unit tests, tests/test_ht, with no warnings
make test        # runs tests/test_ht
make memcheck    # rebuilds everything with -fsanitize=address,undefined, then runs make test
make clean       # removes everything the build produced
```

HW9 has no program of its own, so `make` builds the tests. After `make memcheck` everything is
still built with the sanitizers, so run `make clean && make` to get a normal build.

**`tests/test_ht`** has 44 tests. It prints `PASS` or `FAIL` for each one, then a summary, and
exits 1 if any failed, so `make test` fails too.

| Group | What it checks |
| --- | --- |
| 0 buckets | `ht_create(0)` returns NULL |
| an empty table | size 0, longest chain 0, count of 5 and of 0 is 0 |
| one key added three times | 7 three times: count 3, size 1, longest chain 1 |
| two keys in the same bucket | 5 and 15 with 10 buckets: each count 1, size 2, longest chain 2; 25, never added, counts 0 |
| 1 to 1000, each once | every count is 1, size 1000; 0 and 1001 count 0 |
| Table 2 | the four rows: longest chains 100, 1, 10 and 1 |
| 12 5 22 5 in 10 buckets | the Shine's example: counts 1, 2, 1, size 3, longest chain 2; 32 counts 0 |
| NULL arguments | add returns -1; count, size and longest chain return 0; destroy does nothing |
| destroying full tables | 0 to 9999 twice each in 7 buckets, and 1 to 1000 in 1 bucket, then destroy; `make memcheck` finds any leak |

## Table 2: why row 3 gives 10

Every key 10, 20, …, 10000 is a multiple of 10 and so is 1000, so `key % 1000` is always a
multiple of 10 and only 100 of the 1000 buckets are ever used, 10 keys each. 1009 is prime and
shares no factor with 10, so two keys 10a and 10b land in the same bucket only when a and b are a
multiple of 1009 apart, and a and b run only from 1 to 1000, so every key gets a bucket of its own.

## Design notes

- **`struct ht` and `struct node` are complete only in `ht.c`.** A node is `key`, `count` and
  `next`. The table is `buckets` (an array of `nbuckets` chain heads, NULL for an empty chain),
  `nbuckets`, and `size`, the number of nodes, so `ht_size` doesn't walk every chain.
- **One node per different key.** Adding a key that is already in its chain raises that node's
  `count`; only a new key gets a new node. So `ht_size` counts different keys, and the chains
  hold no duplicates.
- **`ht_add` and `ht_count` share one helper, `find`.** It walks the key's chain from the front,
  comparing every node, until one matches or the chain ends. For 12 5 22 5 in 10 buckets, bucket
  2 is `22 → 12` (22 went in front of 12) and bucket 5 is `5` with count 2. Counting 32 looks in
  bucket 2 and compares 2 nodes, 22 and 12, before the chain ends.
- **`ht_add` checks `malloc` before it touches the table.** If it fails, the function returns -1
  and the table is still as it was.
- **`ht_create` frees the table if the bucket array fails**, so a NULL return leaks nothing.
  `calloc` makes every bucket NULL, so every chain starts empty.
- **`ht_longest_chain` walks every chain** and keeps the longest length.
- Written from the assignment's spec; it follows the usual separate-chaining layout from
  Karumanchi, chapter 14.

## Files

| File | What it is |
| --- | --- |
| `ht.h`, `ht.c` | the table |
| `tests/test_ht.c` | unit tests for the table |
| `Makefile` | `make`, `make test`, `make memcheck`, `make clean` |
| `AI_USAGE.md` | how AI tools were used |
