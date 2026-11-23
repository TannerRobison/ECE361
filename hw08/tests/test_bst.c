// tests/test_bst.c: unit tests for the bst module.
//
//  Prints PASS or FAIL for each test and a summary, and exits 1 if any test
//  failed, so that "make test" stops on a failure.
//
//  ECE 361, Fall 2026, HW8. Tanner Robison.

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "../bst.h"

static int tests_run = 0;
static int tests_failed = 0;

static void check(const char *test_name, bool passed)
{
	tests_run++;
	if (passed) {
		printf("PASS  %s\n", test_name);
	} else {
		tests_failed++;
		printf("FAIL  %s\n", test_name);
	}
}

// the input that crashed the faithful port of search(): any search of a tree
//  with no nodes
static void test_empty_tree(void)
{
	printf("\nan empty tree\n");
	bst_t *tree = bst_create();
	check("create returns a tree", tree != NULL);
	check("size is 0", bst_size(tree) == 0);
	check("height is 0", bst_height(tree) == 0);

	// not 0, so the test shows that contains sets it to 0
	size_t visits = 99;
	check("contains on an empty tree returns false",
	      !bst_contains(tree, 5, &visits));
	check("contains on an empty tree takes 0 visits", visits == 0);
	check("contains with a NULL visits on an empty tree returns false",
	      !bst_contains(tree, 5, NULL));

	bst_destroy(tree);
}

static void test_one_key(void)
{
	printf("\none key\n");
	bst_t *tree = bst_create();
	check("insert returns 0", bst_insert(tree, 42) == 0);
	check("size is 1", bst_size(tree) == 1);
	check("height is 1", bst_height(tree) == 1);

	size_t visits = 0;
	check("42 is found", bst_contains(tree, 42, &visits));
	check("42 is found in 1 visit", visits == 1);
	check("7 is not found", !bst_contains(tree, 7, &visits));
	check("7 is not found in 1 visit", visits == 1);

	bst_destroy(tree);
}

// the original's main: the same seven keys, and the same two searches
static void test_seven_keys(void)
{
	printf("\nthe original's seven keys: 27 14 35 10 19 31 42\n");
	int keys[7] = { 27, 14, 35, 10, 19, 31, 42 };
	bst_t *tree = bst_create();

	bool every_insert_worked = true;
	for (int index = 0; index < 7; index++) {
		if (bst_insert(tree, keys[index]) != 0) {
			every_insert_worked = false;
		}
	}
	check("all 7 inserts return 0", every_insert_worked);
	check("size is 7", bst_size(tree) == 7);
	check("height is 3", bst_height(tree) == 3);

	size_t visits = 0;
	check("31 is found", bst_contains(tree, 31, &visits));
	check("31 is found in 3 visits (27, 35, 31)", visits == 3);
	check("15 is not found", !bst_contains(tree, 15, &visits));
	check("15 is not found in 3 visits (27, 14, 19)", visits == 3);
	check("27, the root, is found", bst_contains(tree, 27, &visits));
	check("27 is found in 1 visit", visits == 1);
	check("contains with a NULL visits finds 31",
	      bst_contains(tree, 31, NULL));

	bool found_every_key = true;
	for (int index = 0; index < 7; index++) {
		if (!bst_contains(tree, keys[index], NULL)) {
			found_every_key = false;
		}
	}
	check("every one of the 7 keys is found", found_every_key);

	bst_destroy(tree);
}

static void test_duplicate(void)
{
	printf("\na duplicate is kept\n");
	bst_t *tree = bst_create();
	check("the first insert of 5 returns 0", bst_insert(tree, 5) == 0);
	check("the second insert of 5 returns 0", bst_insert(tree, 5) == 0);
	check("size is 2", bst_size(tree) == 2);
	check("height is 2 (the second 5 is right of the first)",
	      bst_height(tree) == 2);

	size_t visits = 0;
	check("5 is found", bst_contains(tree, 5, &visits));
	check("5 is found in 1 visit (the first 5)", visits == 1);

	bst_destroy(tree);
}

static void test_increasing_order(void)
{
	printf("\nkeys in increasing order\n");
	// each key is larger than every key before it, so it always goes right:
	//  the tree is one chain, and its height equals its number of keys
	bst_t *tree = bst_create();
	for (int key = 1; key <= 100; key++) {
		bst_insert(tree, key);
	}
	check("1 to 100: size is 100", bst_size(tree) == 100);
	check("1 to 100: height is 100 (a chain)", bst_height(tree) == 100);

	size_t visits = 0;
	check("100 is found", bst_contains(tree, 100, &visits));
	check("100 is found in 100 visits", visits == 100);
	check("101 is not found", !bst_contains(tree, 101, &visits));
	check("101 is not found in 100 visits", visits == 100);

	bst_destroy(tree);
}

static void test_null_arguments(void)
{
	printf("\nNULL arguments\n");
	check("insert into a NULL tree returns -1", bst_insert(NULL, 5) == -1);

	// not 0, so the test shows that contains sets it to 0
	size_t visits = 99;
	check("contains on a NULL tree returns false",
	      !bst_contains(NULL, 5, &visits));
	check("contains on a NULL tree takes 0 visits", visits == 0);
	check("contains on a NULL tree with a NULL visits returns false",
	      !bst_contains(NULL, 5, NULL));

	check("size of a NULL tree is 0", bst_size(NULL) == 0);
	check("height of a NULL tree is 0", bst_height(NULL) == 0);

	bst_destroy(NULL);
	check("destroy NULL does nothing", true);
}

static void test_destroy_full_tree(void)
{
	printf("\ndestroying a full tree\n");
	// 1000 keys in a scrambled order (37 and 1000 share no factor, so key
	//  goes through every value from 0 to 999 exactly once), plus 1000 more
	//  that repeat them
	bst_t *tree = bst_create();
	bool every_insert_worked = true;
	for (int insert_number = 0; insert_number < 2000; insert_number++) {
		int key = (insert_number * 37) % 1000;
		if (bst_insert(tree, key) != 0) {
			every_insert_worked = false;
		}
	}
	check("2000 inserts all return 0", every_insert_worked);
	check("size is 2000", bst_size(tree) == 2000);

	bst_destroy(tree);
	check("destroy a tree of 2000 nodes (make memcheck finds any leak)",
	      true);
}

int main(void)
{
	test_empty_tree();
	test_one_key();
	test_seven_keys();
	test_duplicate();
	test_increasing_order();
	test_null_arguments();
	test_destroy_full_tree();

	printf("\n%d tests, %d passed, %d failed\n", tests_run,
	       tests_run - tests_failed, tests_failed);
	if (tests_failed > 0) {
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}
