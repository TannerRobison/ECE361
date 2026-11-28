# AI Usage — Homework 9

Tanner Robison

## Tools used

**Claude Code (Claude Opus 5.5)**, run from the terminal in `hw09/`.

## What I used it for

I kept the design decisions and handed the programming to Claude, as I did in HW7 and HW8.

Decided by me:

- To plan first. Claude read the PDF and wrote a plan, and I approved it before any code was
  written.
- To write `ht.c` from the assignment's spec, not as a port of Karumanchi's code, since I didn't
  have that code on hand. So the comments don't claim it came from there.
- To follow HW8's conventions: the comment style in the header, the `check()` test harness, and
  the Makefile.
- To leave out the ungraded project step (`aux.c`, `report.c`) for now.
- Every git commit stays mine.

Written by Claude at my direction:

- `ht.h` and `ht.c`.
- `tests/test_ht.c`, including a group for the Shine's example (12 5 22 5 in 10 buckets).
- The `Makefile`, adapted from HW8's.
- `README.md` and this file.

How the work was checked:

- `make` builds with no warnings. `make test` and `make memcheck` pass all 44 tests.
- The tests were checked against broken code, in a copy outside `hw09/`. With the `free` in
  `ht_destroy` removed, `make memcheck` reported the leak and failed. With one Table 2
  expectation changed to a wrong value, that test printed `FAIL` and `make test` failed.
- A simplification agent then reviewed the code for readability. It found little to change and
  made two small edits: `ht_longest_chain` now walks each chain with the same `while` loop as
  `find` and `ht_destroy`, instead of a `for` loop split over two lines, and the
  destroying-full-tables test no longer hides its second pass of adds behind `&&` (which would
  have skipped it if the first pass failed). The tests and their count, 44, are unchanged.

## One thing the model got wrong

In the first run of the broken-expectation check, Claude copied `hw09/` right after
`make memcheck`. The copy came with `.o` files built with the sanitizers, and a normal
`make test` couldn't link them. Claude first read that failing exit status as the test working.
The output showed the real cause, a linker error, so Claude ran `make clean` in the copy and ran
the check again. That time it printed the `FAIL` line.
