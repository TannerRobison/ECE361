#ifndef HT_H
#define HT_H

#include <stddef.h>

// A hash table that counts how many times each key was added, with separate
//  chaining: each bucket is a linked list of the different keys that land in
//  it, and each node holds a key and its count. A key's bucket is
//  key % nbuckets. Keys are never negative.
//
// Below, a live table is one from ht_create that ht_destroy has not freed
//  yet.
//
// ECE 361, Fall 2026, HW9. Tanner Robison.

typedef struct ht ht_t;            /* opaque */

// takes the number of buckets.
//  returns a new, empty table with nbuckets buckets, or NULL if nbuckets is
//  0 or memory runs out (then nothing is left allocated).
//  assumes the caller frees the table with ht_destroy
ht_t   *ht_create(size_t nbuckets);

// takes a table, or NULL.
//  frees every node, the bucket array, and the table; NULL does nothing.
//  returns nothing.
//  assumes t is NULL or a live table, and is not used again afterwards
void    ht_destroy(ht_t *t);

// takes a table and a key.
//  counts one more of key. A key already in its bucket's chain gets its
//  count raised by 1; a new key gets a new node with count 1, at the front
//  of the chain.
//  returns 0, or -1 if t is NULL or memory runs out: then the table is
//  unchanged.
//  assumes t is NULL or a live table, and key is not negative
int     ht_add(ht_t *t, int key);

// takes a table and a key.
//  returns how many times key was added; 0 if never, or if t is NULL.
//  assumes t is NULL or a live table, and key is not negative
size_t  ht_count(const ht_t *t, int key);

// takes a table, or NULL.
//  returns the number of different keys (one per node); 0 for NULL.
//  assumes t is NULL or a live table
size_t  ht_size(const ht_t *t);

// takes a table, or NULL.
//  returns the number of nodes in the longest chain; 0 for an empty table
//  or NULL.
//  assumes t is NULL or a live table
size_t  ht_longest_chain(const ht_t *t);

#endif
