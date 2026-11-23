// bst.c: a binary search tree of int, ported from TutorialsPoint's
//  BinarySearchTree.c. The original keeps one global root; here every tree
//  has its own root in a struct bst, and nothing is global.
//
//  ECE 361, Fall 2026, HW8. Tanner Robison.

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

#include "bst.h"

// came from the original's struct node, unchanged
struct node {
	int data;
	struct node *leftChild;
	struct node *rightChild;
};

// replaces the original's global root. count is kept so that bst_size does
//  not have to walk the whole tree
struct bst {
	struct node *root;
	size_t count;
};

// new; the original has no create, because its tree is the global root
bst_t *bst_create(void)
{
	bst_t *t = malloc(sizeof(bst_t));
	if (t == NULL) {
		return NULL;
	}
	t->root = NULL;
	t->count = 0;
	return t;
}

// came from the original's insert(). The same loop: smaller keys go left,
//  all others go right. Unlike the original, it checks malloc before it
//  touches the tree
int bst_insert(bst_t *t, int key)
{
	if (t == NULL) {
		return -1;
	}

	struct node *tempNode = malloc(sizeof(struct node));
	if (tempNode == NULL) {
		return -1;
	}
	tempNode->data = key;
	tempNode->leftChild = NULL;
	tempNode->rightChild = NULL;

	// if the tree is empty, the new node is the root
	if (t->root == NULL) {
		t->root = tempNode;
	} else {
		struct node *current = t->root;
		struct node *parent;
		while (1) {
			parent = current;

			// go to the left of the tree
			if (key < parent->data) {
				current = current->leftChild;

				// insert to the left
				if (current == NULL) {
					parent->leftChild = tempNode;
					break;
				}
			}
			// go to the right of the tree: an equal key goes here too
			else {
				current = current->rightChild;

				// insert to the right
				if (current == NULL) {
					parent->rightChild = tempNode;
					break;
				}
			}
		}
	}

	t->count++;
	return 0;
}

// came from the original's search(): the same loop, but it counts the nodes
//  it compares instead of printing them.
//  The fix: the original read current->data before checking current for
//  NULL, so searching an empty tree dereferenced a NULL root. Checking
//  current first also ends the loop when the search runs off the tree, which
//  replaces the original's "not found" check inside it
bool bst_contains(const bst_t *t, int key, size_t *visits)
{
	if (t == NULL) {
		if (visits != NULL) {
			*visits = 0;
		}
		return false;
	}

	size_t nodes_compared = 0;
	const struct node *current = t->root;
	while (current != NULL && current->data != key) {
		nodes_compared++;

		// key is smaller, so it can only be on the left
		if (current->data > key) {
			current = current->leftChild;
		}
		// key is larger, so it can only be on the right
		else {
			current = current->rightChild;
		}
	}

	// found: the loop stopped on the match without counting it
	if (current != NULL) {
		nodes_compared++;
	}
	if (visits != NULL) {
		*visits = nodes_compared;
	}
	return current != NULL;
}

// new; the original has no size
size_t bst_size(const bst_t *t)
{
	if (t == NULL) {
		return 0;
	}
	return t->count;
}

// new, for bst_height: the number of nodes on the longest path from node
//  down to a leaf; 0 for NULL
static size_t height_node(const struct node *node)
{
	if (node == NULL) {
		return 0;
	}
	size_t left_height = height_node(node->leftChild);
	size_t right_height = height_node(node->rightChild);

	// this node counts as 1, plus the taller of its two sides
	size_t taller;
	if (left_height > right_height) {
		taller = left_height;
	} else {
		taller = right_height;
	}
	return 1 + taller;
}

// new; the original has no height
size_t bst_height(const bst_t *t)
{
	if (t == NULL) {
		return 0;
	}
	return height_node(t->root);
}

// new, for bst_destroy: frees node and every node below it. Post-order, the
//  children first, because once node is freed its leftChild and rightChild
//  can no longer be read
static void destroy_node(struct node *node)
{
	if (node == NULL) {
		return;
	}
	destroy_node(node->leftChild);
	destroy_node(node->rightChild);
	free(node);
}

// new; the original never frees its nodes
void bst_destroy(bst_t *t)
{
	if (t == NULL) {
		return;
	}
	destroy_node(t->root);
	free(t);
}
