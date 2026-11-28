# Makefile: ECE 361, Fall 2026, HW9. Tanner Robison.
#
#   make           builds the table and its unit tests, tests/test_ht
#   make test      builds and runs the unit tests
#   make memcheck  rebuilds everything with AddressSanitizer and
#                  UndefinedBehaviorSanitizer, then runs make test
#   make clean     removes everything the build produced

CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -I.

# -fno-sanitize-recover=all stops at the first report, so that undefined
# behavior fails the test instead of only printing a warning
SANITIZE = -fsanitize=address,undefined -fno-sanitize-recover=all -g

# HW9 has no program of its own, so make builds the tests
TEST_PROG = tests/test_ht
TEST_OBJS = tests/test_ht.o ht.o

all: $(TEST_PROG)

$(TEST_PROG): $(TEST_OBJS)
	$(CC) $(CFLAGS) -o $@ $(TEST_OBJS)

# Each .o is compiled by make's built-in rule, $(CC) $(CPPFLAGS) $(CFLAGS) -c.
# These lines add the headers each one includes, so that editing a header
# rebuilds exactly the files that read it.
ht.o:             ht.c             ht.h
tests/test_ht.o:  tests/test_ht.c  ht.h

test: $(TEST_PROG)
	./$(TEST_PROG)

# clean first, so that every file is compiled again with the sanitizers.
# The link rule uses $(CFLAGS) too, so the sanitizers are linked in as well.
memcheck:
	$(MAKE) clean
	$(MAKE) test CFLAGS="$(CFLAGS) $(SANITIZE)"

clean:
	rm -f $(TEST_PROG) *.o tests/*.o

.PHONY: all test memcheck clean
