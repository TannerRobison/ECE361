#!/bin/sh
# tests/regress.sh: the scenario tests. For every scenario in scenarios/, runs
#  ./incubator on it and compares the output with the expected files next to
#  it, which have the same name:
#      scenarios/NAME.trace    the expected output of ./incubator NAME.txt
#      scenarios/NAME.report   the expected output of ./incubator NAME.txt --report
#  A scenario needs at least one of the two.
# Prints one PASS or FAIL line per comparison, in the same form as the unit
#  tests, so make test counts them; a FAIL is followed by the first lines of
#  the diff.
# Usage, in project/ after make:   sh tests/regress.sh
# Exits with 1 if any output differs, so that make test fails.
fail=0
count=0

# compare NAME EXPECTED-FILE [--report]: runs ./incubator and diffs
compare() {
    scenario=$1
    expected=$2
    shift 2
    if ./incubator "$scenario" "$@" 2>&1 | diff - "$expected" > tests/diff.txt; then
        echo "PASS: scenario $(basename "$expected")"
    else
        echo "FAIL: scenario $(basename "$expected")"
        head -n 10 tests/diff.txt | sed 's/^/    /'
        fail=1
    fi
}

for scenario in scenarios/*.txt; do
    [ -e "$scenario" ] || break
    count=$((count + 1))
    base=${scenario%.txt}
    found=0
    if [ -e "$base.trace" ]; then
        compare "$scenario" "$base.trace"
        found=1
    fi
    if [ -e "$base.report" ]; then
        compare "$scenario" "$base.report" --report
        found=1
    fi
    if [ "$found" -eq 0 ]; then
        echo "FAIL: scenario $(basename "$scenario") has no .trace or .report"
        fail=1
    fi
done
rm -f tests/diff.txt

if [ "$count" -eq 0 ]; then
    echo "FAIL: scenario: no scenarios in scenarios/"
    fail=1
fi
exit $fail
