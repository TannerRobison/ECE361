# AI Usage — Homework 7

Tanner Robison

## Tools used

**Claude Code (Claude Opus 5.5)**, run from the terminal in `hw07/`.

## What I used it for

I kept the system design and delegated the programming to Claude, the same way I did in HW2.

Decided by me:

- The design of the program: an opaque `istack_t` that grows on the heap, and a `balance`
  program that uses it to check brackets.
- The requirements Claude had to meet: everything in the assignment PDF, with code that is as
  simple and readable as possible and variable names that are descriptive, not shortened.
- That a separate review agent would check the finished code against the PDF before I reviewed
  it myself.
- Every git commit stayed mine.

Written by Claude at my direction:

- `istack.h`, `istack.c` and `balance.c`.
- `tests/test_istack.c`, `regress.sh`, and the files in `inputs/` and `expected/`.
- The `Makefile`, including `make memcheck`.
- `README.md`, including the Part 4 sanitizer runs, and this file.

How the work was checked:

- `make` builds with no warnings, and `make test` and `make memcheck` pass.
- A review agent read the code against the PDF and reported what was missing or unclear.
- I reviewed the code myself before committing.

## One thing the model got wrong

Claude's first `balance.c` treated every `EOF` from `getchar()` as the end of the input. But
`getchar()` also returns `EOF` when a read fails, so a read error was reported as
`balanced: 0 pairs, deepest 0` with exit status 0. The review agent found it by giving
`balance` a directory as standard input. Claude then added a `ferror(stdin)` check after the
loop, so a read error now prints an error message and exits with 1. The tests all passed before
the fix, because none of them makes a read fail.
