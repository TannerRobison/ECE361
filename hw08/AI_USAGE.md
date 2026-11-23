# AI Usage — Homework 8

Tanner Robison

## Tools used

**Claude Code (Claude Opus 5.5)**, run from the terminal in `hw08/`.

## What I used it for

I kept the design decisions and delegated the programming to Claude, the same way I did in HW7.

Decided by me:

- To build the tree from my own project's binary search tree (`project/store.c`), so `bst.c`
  follows the same layout: a struct with `root` and `count`, an insert loop, a recursive height
  with `taller`, and a post-order destroy.
- To give Claude the original `BinarySearchTree.c` from Canvas, instead of having it work from
  its memory of the TutorialsPoint code.
- To skip the optional bonus (`bst_remove`).
- Every git commit stayed mine.

Written by Claude at my direction:

- `bst.h`, `bst.c` and `treestats.c`.
- `tests/test_bst.c`, `regress.sh`, and the files in `inputs/` and `expected/`.
- The `Makefile`, copied from HW7's.
- `README.md` and this file.

How the work was checked:

- Part 2 was done in the order the assignment asks for. Claude first wrote `bst_contains` as a
  faithful port of `search()`, loop and all. `make memcheck` then stopped on the empty-tree test,
  and the report line in the README was copied from that run. Only after that was the loop fixed.
- After the fix, `make` builds with no warnings, and `make test` and `make memcheck` pass: 46 unit
  tests and 5 regression tests.
- The Part 3 outputs in the README are copied from real runs.
- Two review agents went over the finished work. The first made the code simpler and more
  readable: clearer variable names and shorter comments, with the original's names kept. The
  second checked every requirement in the PDF, rebuilt the unfixed loop to confirm the README's
  crash line, and probed edge cases with the sanitizers.
- I reviewed the code myself before committing.

## One thing the model got wrong

In the first `make memcheck` run, the report showed only the sanitizer's error line, with no
`PASS` lines before it. Claude's first explanation, written into this file, was that `make` sends
the tests' output to a pipe. The requirements review found that this was wrong: in a terminal,
`make memcheck` shows the PASS lines too. The lines were lost because Claude ran the command with
its output captured rather than in a terminal, so `printf` buffered it and the sanitizer's exit
threw the buffer away. The same review found that the README's Part 3 explanation was three
sentences, not the two the PDF asks for, and that its "2 log₂ n" claim was not accurate. Both
are fixed.
