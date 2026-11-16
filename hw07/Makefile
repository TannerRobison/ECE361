# Makefile: ECE 361, Fall 2026, HW7. Tanner Robison.
#
#   make           builds ./balance
#   make test      builds and runs the unit tests, then the regression test
#   make memcheck  rebuilds everything with AddressSanitizer and
#                  UndefinedBehaviorSanitizer, then runs make test
#   make clean     removes everything the build produced

CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -I.

# -fno-sanitize-recover=all stops at the first report, so that undefined
# behavior fails the test instead of only printing a warning
SANITIZE = -fsanitize=address,undefined -fno-sanitize-recover=all -g

PROG = balance
OBJS = balance.o istack.o

TEST_PROG = tests/test_istack
TEST_OBJS = tests/test_istack.o istack.o

all: $(PROG)

$(PROG): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

$(TEST_PROG): $(TEST_OBJS)
	$(CC) $(CFLAGS) -o $@ $(TEST_OBJS)

# Each .o is compiled by make's built-in rule, $(CC) $(CPPFLAGS) $(CFLAGS) -c.
# These lines add the headers each one includes, so that editing a header
# rebuilds exactly the files that read it.
balance.o:            balance.c           istack.h
istack.o:             istack.c            istack.h
tests/test_istack.o:  tests/test_istack.c istack.h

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
