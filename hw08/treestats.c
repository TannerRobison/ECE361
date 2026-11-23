// treestats.c: reads integers from standard input until the end of the
//  input, inserts them into a bst in that order, and prints how many there
//  are and how tall the tree is.
//
//  Usage:   ./treestats < file
//
//  Prints exactly one line to standard output:
//      n 7, height 3                  exit status 0
//      empty tree                     exit status 0
//      not a number after 4 values    exit status 1
//  A read error or running out of memory prints a message to standard error
//  instead, with exit status 1.
//
//  ECE 361, Fall 2026, HW8. Tanner Robison.

#include <stdio.h>
#include <stdlib.h>

#include "bst.h"

// reads every integer on standard input into tree, then prints the one line.
//  returns the exit status for main
static int read_and_report(bst_t *tree)
{
	int key;
	int scanf_result;
	while ((scanf_result = scanf("%d", &key)) == 1) {
		if (bst_insert(tree, key) != 0) {
			fprintf(stderr, "treestats: out of memory after %zu values\n",
				bst_size(tree));
			return EXIT_FAILURE;
		}
	}

	// scanf returns 0 when the next thing in the input is not a number,
	//  and EOF at the end of the input or when a read fails
	if (scanf_result == 0) {
		printf("not a number after %zu values\n", bst_size(tree));
		return EXIT_FAILURE;
	}
	if (ferror(stdin)) {
		fprintf(stderr, "treestats: error reading standard input\n");
		return EXIT_FAILURE;
	}

	if (bst_size(tree) == 0) {
		printf("empty tree\n");
	} else {
		printf("n %zu, height %zu\n", bst_size(tree), bst_height(tree));
	}
	return EXIT_SUCCESS;
}

int main(void)
{
	bst_t *tree = bst_create();
	if (tree == NULL) {
		fprintf(stderr, "treestats: out of memory\n");
		return EXIT_FAILURE;
	}

	int exit_status = read_and_report(tree);
	bst_destroy(tree);
	return exit_status;
}
