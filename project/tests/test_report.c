// unit tests for report.c: first and last reading outside 37.0 to 38.0 C.
//  each check prints one PASS or FAIL line; make test counts them.
//  returns 1 if any check failed, 0 otherwise.

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "../report.h"
#include "../store.h"

static int failures = 0;

// the start time every test uses, so ticks are easy to read
#define START ((time_t)1791273600)

// prints PASS or FAIL with a name, and counts the failures
static void check(int ok, const char *name)
{
	if (ok) {
		printf("PASS: %s\n", name);
	} else {
		printf("FAIL: %s\n", name);
		failures++;
	}
}

// inserts a record with only the fields the report looks at filled in, plus
//  the humidity the store sorts by
static void add(store_t *s, int tick, float temp, float rh)
{
	record_t r = {0};
	r.reading.time = START + tick;
	r.reading.temp = temp;
	r.reading.humidity = rh;
	store_insert(s, &r);
}

// prints r into a buffer, so the exact line can be checked
static void print_to(char *buf, size_t size, const report_t *r)
{
	FILE *f = tmpfile();
	if (f == NULL) {
		buf[0] = '\0';
		return;
	}
	report_print(f, r, START);
	rewind(f);
	if (fgets(buf, (int)size, f) == NULL) {
		buf[0] = '\0';
	}
	fclose(f);
}

static void test_never(void)
{
	store_t *s = store_create();
	report_t r = {99, 99, 99};
	check(report_compute(s, &r) == 0, "an empty store returns 0");
	check(r.count == 0, "an empty store: count 0");

	// every reading inside, including both edges of the band
	add(s, 0, 37.5f, 50.0f);
	add(s, 1, 37.0f, 51.0f);
	add(s, 2, 38.0f, 52.0f);
	add(s, 3, 37.9f, 53.0f);
	report_compute(s, &r);
	check(r.count == 0, "never outside, with 37.0 and 38.0: count 0");

	char line[128];
	print_to(line, sizeof line, &r);
	check(strcmp(line, "report: count=0 (condition never held)\n") == 0,
	      "never outside prints the never-held line");

	store_destroy(s);
}

static void test_once(void)
{
	store_t *s = store_create();
	add(s, 0, 37.5f, 50.0f);
	add(s, 10, 36.9f, 50.0f);
	add(s, 20, 37.5f, 50.0f);

	report_t r;
	report_compute(s, &r);
	check(r.count == 1, "outside once: count 1");
	check(r.first == START + 10 && r.last == START + 10,
	      "outside once: first and last are the same tick");

	char line[128];
	print_to(line, sizeof line, &r);
	check(strcmp(line, "report: count=1 first=10 last=10\n") == 0,
	      "outside once prints count=1 first=10 last=10");

	store_destroy(s);
}

static void test_first_and_last(void)
{
	// outside at the first and the last reading. The humidity falls as time
	//  goes on, so the walk, in humidity order, visits them in reverse time
	//  order: a report that took the first and last record visited would
	//  get them backwards
	store_t *s = store_create();
	add(s, 0, 38.1f, 60.0f);
	add(s, 1, 37.5f, 55.0f);
	add(s, 2, 37.5f, 50.0f);
	add(s, 3, 36.0f, 45.0f);
	add(s, 4, 39.0f, 40.0f);

	report_t r;
	report_compute(s, &r);
	check(r.count == 3, "outside at first and last: count 3");
	check(r.first == START + 0, "first is the first reading, tick 0");
	check(r.last == START + 4, "last is the last reading, tick 4");

	char line[128];
	print_to(line, sizeof line, &r);
	check(strcmp(line, "report: count=3 first=0 last=4\n") == 0,
	      "prints count=3 first=0 last=4");

	store_destroy(s);
}

static void test_edges(void)
{
	// just outside each edge counts; exactly on an edge does not
	store_t *s = store_create();
	add(s, 0, 36.9f, 50.0f);
	add(s, 1, 37.0f, 50.0f);
	add(s, 2, 38.0f, 50.0f);
	add(s, 3, 38.1f, 50.0f);

	report_t r;
	report_compute(s, &r);
	check(r.count == 2, "36.9 and 38.1 are outside, 37.0 and 38.0 are not");
	check(r.first == START + 0 && r.last == START + 3,
	      "edges: first tick 0, last tick 3");

	store_destroy(s);
}

static void test_null(void)
{
	store_t *s = store_create();
	report_t r = {7, 7, 7};
	check(report_compute(NULL, &r) == -1, "compute on a NULL store returns -1");
	check(r.count == 7 && r.first == 7 && r.last == 7,
	      "compute on a NULL store leaves *out alone");
	check(report_compute(s, NULL) == -1, "compute with a NULL out returns -1");
	report_print(NULL, &r, START);
	report_print(stdout, NULL, START);
	check(1, "print with a NULL stream or result does nothing");
	store_destroy(s);
}

int main(void)
{
	test_never();
	test_once();
	test_first_and_last();
	test_edges();
	test_null();
	return failures != 0;
}
