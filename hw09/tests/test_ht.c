// tests/test_ht.c: unit tests for the ht module.
//
//  Prints PASS or FAIL for each test and a summary, and exits 1 if any test
//  failed, so that "make test" stops on a failure.
//
//  ECE 361, Fall 2026, HW9. Tanner Robison.

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "../ht.h"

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

// adds first, first + step, ... up to last; true if every add returned 0
static bool add_range(ht_t *t, int first, int last, int step)
{
	bool every_add_worked = true;
	for (int key = first; key <= last; key += step) {
		if (ht_add(t, key) != 0) {
			every_add_worked = false;
		}
	}
	return every_add_worked;
}

static void test_zero_buckets(void)
{
	printf("\n0 buckets\n");
	ht_t *t = ht_create(0);
	check("create with 0 buckets returns NULL", t == NULL);
	ht_destroy(t);
}

static void test_empty_table(void)
{
	printf("\nan empty table\n");
	ht_t *t = ht_create(10);
	check("create returns a table", t != NULL);
	check("size is 0", ht_size(t) == 0);
	check("longest chain is 0", ht_longest_chain(t) == 0);
	check("count of 5 is 0", ht_count(t, 5) == 0);
	check("count of 0 is 0", ht_count(t, 0) == 0);
	ht_destroy(t);
}

static void test_one_key_three_times(void)
{
	printf("\none key added three times\n");
	ht_t *t = ht_create(10);
	bool every_add_worked = true;
	for (int i = 0; i < 3; i++) {
		if (ht_add(t, 7) != 0) {
			every_add_worked = false;
		}
	}
	check("3 adds of 7 all return 0", every_add_worked);
	check("count of 7 is 3", ht_count(t, 7) == 3);
	check("size is 1", ht_size(t) == 1);
	check("longest chain is 1", ht_longest_chain(t) == 1);
	ht_destroy(t);
}

static void test_same_bucket(void)
{
	printf("\ntwo keys in the same bucket\n");
	// 5 % 10 and 15 % 10 are both 5
	ht_t *t = ht_create(10);
	check("add 5 returns 0", ht_add(t, 5) == 0);
	check("add 15 returns 0", ht_add(t, 15) == 0);
	check("count of 5 is 1", ht_count(t, 5) == 1);
	check("count of 15 is 1", ht_count(t, 15) == 1);
	check("count of 25, never added, in the same bucket, is 0",
	      ht_count(t, 25) == 0);
	check("size is 2", ht_size(t) == 2);
	check("longest chain is 2", ht_longest_chain(t) == 2);
	ht_destroy(t);
}

static void test_one_to_thousand(void)
{
	printf("\n1 to 1000, each once\n");
	ht_t *t = ht_create(100);
	check("1000 adds all return 0", add_range(t, 1, 1000, 1));
	bool every_count_is_1 = true;
	for (int key = 1; key <= 1000; key++) {
		if (ht_count(t, key) != 1) {
			every_count_is_1 = false;
		}
	}
	check("every key from 1 to 1000 is counted once", every_count_is_1);
	check("count of 0, never added, is 0", ht_count(t, 0) == 0);
	check("count of 1001, never added, is 0", ht_count(t, 1001) == 0);
	check("size is 1000", ht_size(t) == 1000);
	ht_destroy(t);
}

// one row of Table 2: adds first, first + step, ... up to last to a table
//  of nbuckets buckets, and checks its longest chain
static void check_longest_chain(const char *test_name, int first, int last,
				int step, size_t nbuckets, size_t expected)
{
	ht_t *t = ht_create(nbuckets);
	bool every_add_worked = add_range(t, first, last, step);
	check(test_name, every_add_worked && ht_longest_chain(t) == expected);
	ht_destroy(t);
}

static void test_table_2(void)
{
	printf("\nTable 2: the longest chain\n");
	check_longest_chain("1..1000 in 10 buckets: longest chain 100",
			    1, 1000, 1, 10, 100);
	check_longest_chain("1..1000 in 1000 buckets: longest chain 1",
			    1, 1000, 1, 1000, 1);
	check_longest_chain("10, 20, ..., 10000 in 1000 buckets: longest chain 10",
			    10, 10000, 10, 1000, 10);
	check_longest_chain("10, 20, ..., 10000 in 1009 buckets: longest chain 1",
			    10, 10000, 10, 1009, 1);
}

// the Shine's example: 12 5 22 5 with 10 buckets. Bucket 2 is 22 -> 12
//  (22 went in front of 12), bucket 5 is 5 with count 2
static void test_shine_example(void)
{
	printf("\n12 5 22 5 in 10 buckets\n");
	ht_t *t = ht_create(10);
	ht_add(t, 12);
	ht_add(t, 5);
	ht_add(t, 22);
	ht_add(t, 5);
	check("count of 12 is 1", ht_count(t, 12) == 1);
	check("count of 5 is 2", ht_count(t, 5) == 2);
	check("count of 22 is 1", ht_count(t, 22) == 1);
	check("count of 32, never added, is 0", ht_count(t, 32) == 0);
	check("size is 3", ht_size(t) == 3);
	check("longest chain is 2", ht_longest_chain(t) == 2);
	ht_destroy(t);
}

static void test_null_arguments(void)
{
	printf("\nNULL arguments\n");
	check("add to a NULL table returns -1", ht_add(NULL, 5) == -1);
	check("count in a NULL table is 0", ht_count(NULL, 5) == 0);
	check("size of a NULL table is 0", ht_size(NULL) == 0);
	check("longest chain of a NULL table is 0",
	      ht_longest_chain(NULL) == 0);
	ht_destroy(NULL);
	check("destroy NULL does nothing", true);
}

static void test_destroy_full_tables(void)
{
	printf("\ndestroying full tables\n");
	// 0 to 9999, twice each, in 7 buckets: long chains of counted keys
	ht_t *t = ht_create(7);
	bool first_pass_worked = add_range(t, 0, 9999, 1);
	bool second_pass_worked = add_range(t, 0, 9999, 1);
	check("20000 adds in 7 buckets all return 0",
	      first_pass_worked && second_pass_worked);
	check("size is 10000", ht_size(t) == 10000);
	check("count of 9999 is 2", ht_count(t, 9999) == 2);
	ht_destroy(t);
	check("destroy a table of 10000 nodes in 7 buckets "
	      "(make memcheck finds any leak)", true);

	// 1 bucket: every key in one chain
	t = ht_create(1);
	check("1000 adds in 1 bucket all return 0", add_range(t, 1, 1000, 1));
	check("longest chain is 1000", ht_longest_chain(t) == 1000);
	ht_destroy(t);
	check("destroy a table of 1000 nodes in 1 bucket "
	      "(make memcheck finds any leak)", true);
}

int main(void)
{
	test_zero_buckets();
	test_empty_table();
	test_one_key_three_times();
	test_same_bucket();
	test_one_to_thousand();
	test_table_2();
	test_shine_example();
	test_null_arguments();
	test_destroy_full_tables();

	printf("\n%d tests, %d passed, %d failed\n", tests_run,
	       tests_run - tests_failed, tests_failed);
	if (tests_failed > 0) {
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}
