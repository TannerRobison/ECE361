#!/bin/sh
# regress.sh: the HW8 regression test. Runs ./treestats on every file in
# inputs/, adds its exit status as a last line, and compares the result with
# the file of the same name in expected/.
# Usage, in hw08/ after make:   sh regress.sh
# Exits with 1 if any result differs or there are no inputs, so that
# make test fails.
fail=0
count=0
for input in inputs/*.txt; do
    [ -e "$input" ] || break
    count=$((count + 1))
    name=$(basename "$input")
    if { ./treestats < "$input"; echo "exit status $?"; } | diff - "expected/$name" > /dev/null; then
        echo "PASS  regression $name"
    else
        echo "FAIL  regression $name"
        fail=1
    fi
done
if [ "$count" -eq 0 ]; then
    echo "FAIL  regression: no inputs in inputs/"
    fail=1
fi
exit $fail
