# the assignment names gcc: make test must build with gcc -std=c11 -Wall -Wextra
CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic
LDLIB  = -lm
LDFILEC= iom361_r4.c sensor.c fsm.c store.c aux.c report.c
LDFILEH= iom361_r4.h sensor.h fsm.h store.h aux.h report.h

# tests run under the sanitizers; -fno-sanitize-recover makes undefined
#  behavior stop the test instead of printing a warning and going on
TESTFLAGS = $(CFLAGS) -g -I. -fsanitize=address,undefined -fno-sanitize-recover=all
TESTS     = tests/test_store tests/test_aux tests/test_report tests/test_fsm tests/test_sensor

incubator: main.c $(LDFILEC) $(LDFILEH)
	$(CC) $(CFLAGS) main.c $(LDFILEC) -o incubator $(LDLIB)

run: incubator
	./incubator

tests/test_store: tests/test_store.c store.c store.h fsm.h sensor.h
	$(CC) $(TESTFLAGS) tests/test_store.c store.c -o $@ $(LDLIB)

tests/test_aux: tests/test_aux.c aux.c aux.h fsm.h sensor.h
	$(CC) $(TESTFLAGS) tests/test_aux.c aux.c -o $@ $(LDLIB)

tests/test_report: tests/test_report.c report.c report.h store.c store.h fsm.h sensor.h
	$(CC) $(TESTFLAGS) tests/test_report.c report.c store.c -o $@ $(LDLIB)

tests/test_fsm: tests/test_fsm.c fsm.c fsm.h sensor.h
	$(CC) $(TESTFLAGS) tests/test_fsm.c fsm.c -o $@ $(LDLIB)

tests/test_sensor: tests/test_sensor.c sensor.c sensor.h fsm.h iom361_r4.c iom361_r4.h
	$(CC) $(TESTFLAGS) tests/test_sensor.c sensor.c iom361_r4.c -o $@ $(LDLIB)

# runs every unit test, then the scenario tests (tests/regress.sh), then
#  prints one line: how many checks passed and failed.
#  a test that crashes or trips a sanitizer without printing a FAIL line
#  counts as one failure
test: $(TESTS) incubator
	@rm -f tests/results.txt
	@for t in $(TESTS) tests/regress.sh; do \
		case $$t in \
			*.sh) sh $$t > tests/out.txt 2>&1 ;; \
			*)    ./$$t > tests/out.txt 2>&1 ;; \
		esac; rc=$$?; \
		cat tests/out.txt; cat tests/out.txt >> tests/results.txt; \
		if [ $$rc -ne 0 ] && ! grep -q '^FAIL' tests/out.txt; then \
			echo "FAIL: $$t exited with status $$rc" | tee -a tests/results.txt; \
		fi; \
	done; \
	echo "$$(grep -c '^PASS' tests/results.txt) passed, $$(grep -c '^FAIL' tests/results.txt) failed"

# tests/*.dSYM: the debug info clang -g leaves next to each test on macOS
clean:
	rm -f incubator *.o $(TESTS) tests/out.txt tests/results.txt tests/diff.txt
	rm -rf tests/*.dSYM

.PHONY: run test clean
