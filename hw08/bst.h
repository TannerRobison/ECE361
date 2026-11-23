#ifndef BST_H
#define BST_H

#include <stdbool.h>
#include <stddef.h>

// A binary search tree of int, ported from TutorialsPoint's BinarySearchTree.c.
//  Smaller keys go left and all others go right, so an equal key is kept, in
//  the right subtree. Each key is one node on the heap.
//
// Below, a live tree is one from bst_create that bst_destroy has not freed
//  yet.
//
// ECE 361, Fall 2026, HW8. Tanner Robison.

typedef struct bst bst_t;          /* opaque */

// takes nothing.
//  returns a new, empty tree, or NULL if memory runs out.
//  assumes the caller frees the tree with bst_destroy
bst_t *bst_create(void);

// takes a tree, or NULL.
//  frees every node and then the tree; NULL does nothing.
//  returns nothing.
//  assumes t is NULL or a live tree, and is not used again afterwards
void    bst_destroy(bst_t *t);

// takes a tree and a key.
//  adds key as a new leaf, as the original does: smaller keys go left, all
//  others right, so a key already in the tree is kept again, to its right.
//  returns 0, or -1 if t is NULL or memory runs out: then the tree is
//  unchanged.
//  assumes t is NULL or a live tree
int     bst_insert(bst_t *t, int key);

// takes a tree, a key, and where to put the number of visits (may be NULL).
//  searches down from the root, as insert does, until it finds key or runs
//  out of nodes.
//  returns true if key is in the tree. If visits is not NULL, *visits is the
//  number of nodes compared, found or not. For a NULL t: false, 0 visits.
//  assumes t is NULL or a live tree
bool    bst_contains(const bst_t *t, int key, size_t *visits);

// takes a tree, or NULL.
//  returns the number of keys, duplicates included; 0 for NULL.
//  assumes t is NULL or a live tree
size_t  bst_size(const bst_t *t);

// takes a tree, or NULL.
//  returns the number of nodes on the longest path from the root down:
//  0 for an empty tree, 1 for one node; 0 for NULL.
//  assumes t is NULL or a live tree
size_t  bst_height(const bst_t *t);

#endif
