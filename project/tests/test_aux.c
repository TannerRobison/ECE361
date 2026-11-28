// unit tests for aux.c: the event-history stack.
//  each check prints one PASS or FAIL line; make test counts them.
//  returns 1 if any check failed, 0 otherwise.

#include <stdint.h>
#include <stdio.h>

#include "../aux.h"

static int failures = 0;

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

// builds an entry whose fields all follow from i, so any entry can be checked
static aux_event_t make_event(uint32_t i)
{
	aux_event_t e;
	e.tick = i;
	e.event = (event_t)(i % N_EVENTS);
	e.from = (state_t)(i % N_STATES);
	e.to = (state_t)((i + 1) % N_STATES);
	return e;
}

// 1 if every field of e is what make_event(i) gives
static int is_event(const aux_event_t *e, uint32_t i)
{
	aux_event_t want = make_event(i);
	return e->tick == want.tick && e->event == want.event &&
	       e->from == want.from && e->to == want.to;
}

static void test_empty(void)
{
	aux_t *s = aux_create();
	check(s != NULL, "create returns a stack");
	check(aux_count(s) == 0, "a new stack holds 0");
	check(aux_is_empty(s), "a new stack is empty");
	check(aux_capacity(s) == AUX_START, "a new stack has room for 8");

	aux_event_t e = make_event(42);
	check(aux_pop(s, &e) == -1, "pop on an empty stack returns -1");
	check(is_event(&e, 42), "pop on an empty stack leaves *e alone");
	check(aux_peek(s, &e) == -1, "peek on an empty stack returns -1");
	check(is_event(&e, 42), "peek on an empty stack leaves *e alone");
	check(aux_pop(s, NULL) == -1, "pop with a NULL e on an empty stack returns -1");

	aux_destroy(s);
}

static void test_lifo(void)
{
	aux_t *s = aux_create();
	for (uint32_t i = 1; i <= 3; i++) {
		aux_event_t e = make_event(i);
		aux_push(s, &e);
	}

	aux_event_t e;
	check(aux_peek(s, &e) == 0 && is_event(&e, 3), "peek gives the last push");
	check(aux_count(s) == 3, "peek leaves the entry on the stack");
	check(aux_pop(s, &e) == 0 && is_event(&e, 3), "first pop gives 3");
	check(aux_pop(s, &e) == 0 && is_event(&e, 2), "second pop gives 2");
	check(aux_pop(s, NULL) == 0 && aux_count(s) == 0, "pop with a NULL e still pops");

	aux_destroy(s);
}

static void test_growth(void)
{
	aux_t *s = aux_create();
	int ok = 1;
	for (uint32_t i = 0; i < AUX_START; i++) {
		aux_event_t e = make_event(i);
		ok = ok && aux_push(s, &e) == 0;
	}
	check(ok && aux_count(s) == 8 && aux_capacity(s) == 8, "full at 8");

	aux_event_t e = make_event(8);
	check(aux_push(s, &e) == 0, "the 9th push succeeds");
	check(aux_capacity(s) == 16, "the 9th push doubles the room to 16");
	check(aux_count(s) == 9, "9 held after growing");

	// last in, first out after growing: 8 down to 0, every field intact
	ok = 1;
	for (int i = 8; i >= 0; i--) {
		ok = ok && aux_pop(s, &e) == 0 && is_event(&e, (uint32_t)i);
	}
	check(ok, "after growing, pops give 8 down to 0");
	check(aux_is_empty(s), "empty after popping everything");
	check(aux_capacity(s) == 16, "popping does not shrink the room");

	aux_destroy(s);
}

static void test_many(void)
{
	aux_t *s = aux_create();
	int ok = 1;
	for (uint32_t i = 0; i < 1000; i++) {
		aux_event_t e = make_event(i);
		ok = ok && aux_push(s, &e) == 0;
	}
	check(ok && aux_count(s) == 1000, "1000 pushes succeed");
	check(aux_capacity(s) == 1024, "1000 pushes give room for 1024");

	ok = 1;
	for (int i = 999; i >= 0; i--) {
		aux_event_t e;
		ok = ok && aux_pop(s, &e) == 0 && is_event(&e, (uint32_t)i);
	}
	check(ok, "1000 pops give 999 down to 0");

	aux_destroy(s);
}

static void test_recent(void)
{
	aux_t *s = aux_create();
	aux_event_t out[10];

	check(aux_recent(s, out, 10) == 0, "recent on an empty stack gives 0");

	for (uint32_t i = 0; i < 3; i++) {
		aux_event_t e = make_event(i);
		aux_push(s, &e);
	}
	size_t n = aux_recent(s, out, 10);
	check(n == 3, "recent with fewer than max gives the count");
	check(n == 3 && is_event(&out[0], 2) && is_event(&out[2], 0),
	      "recent gives newest first");

	for (uint32_t i = 3; i < 20; i++) {
		aux_event_t e = make_event(i);
		aux_push(s, &e);
	}
	n = aux_recent(s, out, 10);
	int ok = n == 10;
	for (size_t i = 0; ok && i < n; i++) {
		ok = is_event(&out[i], (uint32_t)(19 - i));
	}
	check(ok, "recent with more than max gives the newest 10, 19 down to 10");
	check(aux_count(s) == 20, "recent leaves the stack unchanged");
	check(aux_recent(s, NULL, 10) == 0, "recent with a NULL out gives 0");
	check(aux_recent(s, out, 0) == 0, "recent with max 0 gives 0");

	aux_destroy(s);
}

static void test_null(void)
{
	aux_event_t e = make_event(7);
	check(aux_push(NULL, &e) == -1, "push on a NULL stack returns -1");
	check(aux_pop(NULL, &e) == -1 && is_event(&e, 7), "pop on a NULL stack returns -1");
	check(aux_peek(NULL, &e) == -1 && is_event(&e, 7), "peek on a NULL stack returns -1");
	check(aux_count(NULL) == 0, "count of NULL is 0");
	check(aux_is_empty(NULL), "NULL is empty");
	check(aux_capacity(NULL) == 0, "capacity of NULL is 0");
	check(aux_recent(NULL, &e, 1) == 0, "recent on a NULL stack gives 0");
	aux_destroy(NULL);
	check(1, "destroy NULL does nothing");

	aux_t *s = aux_create();
	check(aux_push(s, NULL) == -1 && aux_count(s) == 0,
	      "push of a NULL entry returns -1 and leaves the stack alone");
	aux_destroy(s);
}

static void test_two_stacks(void)
{
	aux_t *a = aux_create();
	aux_t *b = aux_create();
	for (uint32_t i = 0; i < 10; i++) {
		aux_event_t e = make_event(i);
		aux_push(i % 2 ? b : a, &e);
	}
	aux_event_t e;
	check(aux_count(a) == 5 && aux_count(b) == 5, "interleaved pushes stay apart");
	aux_destroy(a);
	check(aux_peek(b, &e) == 0 && is_event(&e, 9),
	      "destroying one stack leaves the other working");
	aux_destroy(b);
}

static void test_destroy_full(void)
{
	aux_t *s = aux_create();
	for (uint32_t i = 0; i < 100; i++) {
		aux_event_t e = make_event(i);
		aux_push(s, &e);
	}
	check(aux_count(s) == 100, "100 held before destroy");
	// the sanitizer reports a leak if destroy misses anything
	aux_destroy(s);
	check(1, "destroy a stack that is not empty");
}

int main(void)
{
	test_empty();
	test_lifo();
	test_growth();
	test_many();
	test_recent();
	test_null();
	test_two_stacks();
	test_destroy_full();
	return failures != 0;
}
