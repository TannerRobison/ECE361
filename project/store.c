#include <stdlib.h>

#include "store.h"

// one record and its two subtrees: smaller keys on the left, equal or larger
//  keys on the right
struct node {
	record_t record;
	struct node *left;
	struct node *right;
};

// count is kept up to date by store_insert, so store_count does not have to
//  walk the tree
struct store {
	struct node *root;
	size_t count;
};

store_t *store_create(void)
{
	store_t *store = malloc(sizeof(store_t));
	if (store == NULL) {
		return NULL;
	}
	store->root = NULL;
	store->count = 0;
	return store;
}

// the key of a humidity: the cast drops the fraction, so 45.2 and 45.7 both
//  give 45. Used by record_compare and store_find_by_key so they always agree
static int rh_key(float rh)
{
	return (int)rh;
}

int record_compare(const record_t *a, const record_t *b)
{
	int key_a = rh_key(a->reading.humidity);
	int key_b = rh_key(b->reading.humidity);

	if (key_a < key_b) {
		return -1;
	} else if (key_a > key_b) {
		return 1;
	} else {
		return 0;
	}
}

static struct node *create_node(const record_t *record)
{
	struct node *n = malloc(sizeof(struct node));
	if (n == NULL) {
		return NULL;
	}
	n->record = *record;
	n->left = NULL;
	n->right = NULL;
	return n;
}

int store_insert(store_t *store, const record_t *record)
{
	if (store == NULL || record == NULL) {
		return -1;
	}

	struct node *n = create_node(record);
	if (n == NULL) {
		return -1;
	}

	if (store->root == NULL) {
		store->root = n;
	} else {
		// go down from the root until there is an empty spot to link n into
		struct node *cur = store->root;
		while (1) {
			if (record_compare(record, &cur->record) < 0) {
				if (cur->left == NULL) {
					cur->left = n;
					break;
				}
				cur = cur->left;
			} else {
				// equal keys go right too, so duplicates stay in
				//  insertion order
				if (cur->right == NULL) {
					cur->right = n;
					break;
				}
				cur = cur->right;
			}
		}
	}

	store->count++;
	return 0;
}

size_t store_count(const store_t *store)
{
	if (store == NULL) {
		return 0;
	}
	return store->count;
}

// in order: left subtree, this node, right subtree, so the records come out
//  sorted by key
static void walk_node(const struct node *node, store_visit_fn callback,
		      void *context)
{
	if (node == NULL) {
		return;
	}
	walk_node(node->left, callback, context);
	callback(&node->record, context);
	walk_node(node->right, callback, context);
}

void store_walk(const store_t *store, store_visit_fn callback, void *context)
{
	if (store == NULL || callback == NULL) {
		return;
	}
	walk_node(store->root, callback, context);
}

size_t store_find_by_key(const store_t *store, store_visit_fn callback,
			 void *context, int key)
{
	if (store == NULL) {
		return 0;
	}

	// search down one path, like insert. Equal keys are inserted to the
	//  right, so every duplicate of key is below the first match, on its right
	size_t found = 0;
	const struct node *cur = store->root;
	while (cur != NULL) {
		int cur_key = rh_key(cur->record.reading.humidity);
		if (key < cur_key) {
			cur = cur->left;
		} else if (key > cur_key) {
			cur = cur->right;
		} else {
			// match: report it, then keep looking right for duplicates
			if (callback != NULL) {
				callback(&cur->record, context);
			}
			found++;
			cur = cur->right;
		}
	}
	return found;
}

// frees every node below and including node. Post-order: both children are
//  freed before the node itself, because once node is freed its left and
//  right pointers can no longer be read
static void destroy_node(struct node *node)
{
	if (node == NULL) {
		return;
	}
	destroy_node(node->left);
	destroy_node(node->right);
	free(node);
}

void store_destroy(store_t *store)
{
	if (store == NULL) {
		return;
	}
	destroy_node(store->root);
	free(store);
}

// number of nodes on the longest path from node down to a leaf; 0 for NULL
static int height_node(const struct node *node)
{
	if (node == NULL) {
		return 0;
	}
	int left = height_node(node->left);
	int right = height_node(node->right);

	// this node counts as 1, plus the taller of its two sides
	int taller;
	if (left > right) {
		taller = left;
	} else {
		taller = right;
	}
	return 1 + taller;
}

int store_height(const store_t *store)
{
	if (store == NULL) {
		return 0;
	}
	return height_node(store->root);
}
