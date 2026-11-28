// ht.c: a hash table that counts how many times each key was added, with
//  separate chaining. The structs are complete only here, and nothing is
//  global.
//
//  ECE 361, Fall 2026, HW9. Tanner Robison.

#include <stddef.h>
#include <stdlib.h>

#include "ht.h"

// one different key in a chain, and how many times it was added
struct node {
	int key;
	size_t count;
	struct node *next;
};

// buckets is an array of nbuckets chains; NULL is an empty chain. size is
//  the number of nodes, so that ht_size does not have to walk every chain
struct ht {
	struct node **buckets;
	size_t nbuckets;
	size_t size;
};

// the index of key's bucket. Keys are never negative, so converting key to
//  size_t keeps its value
static size_t bucket_of(const ht_t *t, int key)
{
	return (size_t)key % t->nbuckets;
}

// the node for key in its bucket's chain, or NULL if key was never added.
//  Compares key with every node from the front of the chain until one
//  matches
static struct node *find(const ht_t *t, int key)
{
	struct node *current = t->buckets[bucket_of(t, key)];
	while (current != NULL && current->key != key) {
		current = current->next;
	}
	return current;
}

ht_t *ht_create(size_t nbuckets)
{
	if (nbuckets == 0) {
		return NULL;
	}

	ht_t *t = malloc(sizeof(ht_t));
	if (t == NULL) {
		return NULL;
	}

	// calloc sets every bucket to NULL, so every chain starts empty
	t->buckets = calloc(nbuckets, sizeof(struct node *));
	if (t->buckets == NULL) {
		free(t);
		return NULL;
	}
	t->nbuckets = nbuckets;
	t->size = 0;
	return t;
}

void ht_destroy(ht_t *t)
{
	if (t == NULL) {
		return;
	}
	for (size_t bucket = 0; bucket < t->nbuckets; bucket++) {
		struct node *current = t->buckets[bucket];
		while (current != NULL) {
			// read next before current is freed
			struct node *next = current->next;
			free(current);
			current = next;
		}
	}
	free(t->buckets);
	free(t);
}

int ht_add(ht_t *t, int key)
{
	if (t == NULL) {
		return -1;
	}

	// a key already in the chain: one more of it
	struct node *found = find(t, key);
	if (found != NULL) {
		found->count++;
		return 0;
	}

	// a new key: a new node, checked before the table is touched
	struct node *new_node = malloc(sizeof(struct node));
	if (new_node == NULL) {
		return -1;
	}
	new_node->key = key;
	new_node->count = 1;

	// at the front of the chain: the old front comes after it
	size_t bucket = bucket_of(t, key);
	new_node->next = t->buckets[bucket];
	t->buckets[bucket] = new_node;

	t->size++;
	return 0;
}

size_t ht_count(const ht_t *t, int key)
{
	if (t == NULL) {
		return 0;
	}
	const struct node *found = find(t, key);
	if (found == NULL) {
		return 0;
	}
	return found->count;
}

size_t ht_size(const ht_t *t)
{
	if (t == NULL) {
		return 0;
	}
	return t->size;
}

size_t ht_longest_chain(const ht_t *t)
{
	if (t == NULL) {
		return 0;
	}
	size_t longest = 0;
	for (size_t bucket = 0; bucket < t->nbuckets; bucket++) {
		// walk this chain, counting its nodes
		size_t length = 0;
		const struct node *current = t->buckets[bucket];
		while (current != NULL) {
			length++;
			current = current->next;
		}
		if (length > longest) {
			longest = length;
		}
	}
	return longest;
}
