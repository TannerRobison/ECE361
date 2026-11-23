# Makefile: ECE 361, Fall 2026, HW8. Tanner Robison.
#
#   make           builds ./treestats
#   make test      builds and runs the unit tests, then the regression test
#   make memcheck  rebuilds everything with AddressSanitizer and
#                  UndefinedBehaviorSanitizer, then runs make test
#   make clean     removes everything the build produced

CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -I.

# -fno-sanitize-recover=all stops at the first report, so that undefined
# behavior fails the test instead of only printing a warning
SANITIZE = -fsanitize=address,undefined -fno-sanitize-recover=all -g

PROG = treestats
OBJS = treestats.o bst.o

TEST_PROG = tests/test_bst
TEST_OBJS = tests/test_bst.o bst.o

all: $(PROG)

$(PROG): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

$(TEST_PROG): $(TEST_OBJS)
	$(CC) $(CFLAGS) -o $@ $(TEST_OBJS)

# Each .o is compiled by make's built-in rule, $(CC) $(CPPFLAGS) $(CFLAGS) -c.
# These lines add the headers each one includes, so that editing a header
# rebuilds exactly the files that read it.
treestats.o:       treestats.c       bst.h
bst.o:             bst.c             bst.h
tests/test_bst.o:  tests/test_bst.c  bst.h

test: $(PROG) $(TEST_PROG)
	./$(TEST_PROG)
	sh regress.sh

# clean first, so that every file is compiled again with the sanitizers.
# The link rules use $(CFLAGS) too, so the sanitizers are linked in as well.
memcheck:
	$(MAKE) clean
	$(MAKE) test CFLAGS="$(CFLAGS) $(SANITIZE)"

clean:
	rm -f $(PROG) $(TEST_PROG) *.o tests/*.o

.PHONY: all test memcheck clean
