# ECE 361 Homework 7: istack, a stack of int that grows, and a bracket checker

Tanner Robison, Fall 2026.

`istack` is a stack of `int` on the heap. It starts with room for 8 values and doubles with
`realloc` whenever it is full. `balance` uses it to check the brackets on standard input.

## Build and run

```sh
make                              # builds ./balance, with no warnings
./balance < inputs/balanced.txt   # balanced: 8 pairs, deepest 3
make clean                        # removes everything the build produced
```

`balance` reads one character at a time. It pushes every `(`, `[` and `{`, and pops for every
`)`, `]` and `}`, including brackets in comments and strings. It stops at the first error and
prints exactly one line to standard output. Lines and columns count from 1, and a tab counts as
one column.

| Result | Example | Exit status |
| --- | --- | --- |
| balanced | `balanced: 6 pairs, deepest 3` | 0 |
| wrong closer | `line 1, column 8: found ')', expected ']'` | 1 |
| closer with nothing open | `line 1, column 12: found ')', nothing open` | 1 |
| brackets left open | `end of input: 2 still open, innermost '('` | 1 |

## Test

```sh
make test        # the unit tests, then the regression test
make memcheck    # rebuilds everything with -fsanitize=address,undefined, then runs make test
```

`make test` runs `tests/test_istack` and then `sh regress.sh`. If either one fails, `make test`
fails.

**`tests/test_istack`** has 58 tests. It prints `PASS` or `FAIL` for each one, then a summary,
and exits 1 if any failed.

| Group | What it checks |
| --- | --- |
| an empty stack | pop and peek return -1 and leave `*v` alone; count 0, empty, capacity 8 |
| last in, first out | push 1, 2, 3; peek gives 3 and keeps it; pops give 3, 2; pop with a NULL `v` |
| growth | full at 8; the 9th push doubles the room to 16 and keeps 0 to 8 in order |
| 1000 pushes and pops | capacity 1024; pops come back 999 down to 0; the room never shrinks |
| `istack_to_array` | bottom first, `*n` correct, and a copy: changing either one leaves the other alone |
| NULL arguments | every function with a NULL stack, and `istack_to_array` with a NULL `n` |
| two stacks | interleaved pushes stay apart; destroying one leaves the other working |
| destroying a stack that is not empty | 100 values held, then destroy; `make memcheck` finds any leak |

**`regress.sh`** runs `./balance` on every file in `inputs/`, adds `exit status N` as a last line,
and `diff`s that against the file of the same name in `expected/`.

| Input | What it covers |
| --- | --- |
| `balanced.txt` | C code with brackets in a comment and in a string |
| `deep.txt` | 20 deep, all three kinds, so the stack grows from 8 to 16 to 32 |
| `mismatch.txt` | `found ')', expected ']'` |
| `mismatch_line3.txt` | a wrong closer on line 3, after a tab, to check line and column counting |
| `nothing_open.txt` | `found ')', nothing open` |
| `still_open.txt` | `end of input: 2 still open, innermost '('` |
| `empty.txt` | an empty file: `balanced: 0 pairs, deepest 0` |

**`make memcheck`** runs `make clean`, then compiles and links everything again with
`-fsanitize=address,undefined -fno-sanitize-recover=all -g`, and runs `make test`.
`-fno-sanitize-recover=all` makes undefined behavior stop the program, instead of printing a
warning and carrying on. Leaks are found on Linux only. A leak in `balance` changes its exit
status to 23, so the regression test fails. On macOS, find leaks with
`leaks --atExit -- ./tests/test_istack`. After `make memcheck` the programs are still built with
the sanitizers, so run `make clean && make` to get a normal build.

## Design notes

- **`struct istack` is complete only in `istack.c`.** It has `values`, the one array on the heap
  (bottom first), plus `count` and `capacity`. Everything else sees the opaque `istack_t`.
- **`istack_push` reallocs into a second pointer, `bigger_values`.** If `realloc` fails, it
  returns NULL but leaves the old array where it was. `s->data = realloc(s->data, ...)` would
  overwrite the only pointer to that array with NULL. The values would be lost, the array leaked,
  and the stack broken. With a second pointer, a failed push returns -1 and the stack is
  unchanged. Before doubling, push also checks that `capacity * 2 * sizeof(int)` fits in a
  `size_t`.
- **`istack_create` frees the struct if the array can't be allocated**, so a NULL return leaks
  nothing.
- **`istack_to_array` returns a copy**, and the caller frees it. It sets `*n = 0` first, so every
  failure (NULL stack, empty stack, malloc failing) leaves `*n` at 0. With a NULL `n` it returns
  NULL, because it would have nowhere to say how many values there are.
- **`balance` destroys its stack in exactly one place.** `main` creates the stack, calls
  `check_brackets`, then destroys the stack and returns the exit status. Every way out of
  `check_brackets` is a `return`, so every path goes through that one `istack_destroy`.
- **`balance` pushes the opening bracket itself** (a `char` fits in an `int`), so the top of the
  stack says which closer is expected and which bracket is innermost.

## Part 4: Break it on purpose

Each bug was made on its own, run with `make memcheck`, and then undone. Below each is the first
line of the sanitizer's report. The process ID and the addresses are different on every run.

**(1) Destroy the same stack twice.** I added a second `istack_destroy(stack);` right after the
first one in `test_destroy_not_empty` in `tests/test_istack.c`.

```
==8265==ERROR: AddressSanitizer: heap-use-after-free on address 0x7b9e58de02e0 at pc 0x556fbfe82528 bp 0x7ffde47ce5b0 sp 0x7ffde47ce5a0
```

The first destroy freed the 24-byte struct, so the second destroy read `stack->values` from
freed memory (`istack.c:38`), and AddressSanitizer stopped there before the double free itself
could happen.

**(2) Push onto a stack after destroying it.** I added `istack_push(stack, 1);` right after the
`istack_destroy(stack);` in `test_destroy_not_empty`.

```
==8285==ERROR: AddressSanitizer: heap-use-after-free on address 0x7b99da1e02e8 at pc 0x55cd8103e5e2 bp 0x7ffef143dd70 sp 0x7ffef143dd60
```

Destroy had returned the struct to the heap, so push read `stack->count` through the dangling
pointer, 8 bytes into the freed struct (`istack.c:48`).

**(3) Leave out `istack_destroy` in `balance.c`.** I deleted the `istack_destroy(open_brackets);`
line in `main`.

```
==8312==ERROR: LeakSanitizer: detected memory leaks
```

`balance` exited with the 24-byte struct and its array still allocated and no pointer left to
them, so LeakSanitizer reported the leak and set the exit status to 23, failing all seven
regression tests.

After each bug was undone, `make memcheck` passed again with no sanitizer report.

## Files

| File | What it is |
| --- | --- |
| `istack.h`, `istack.c` | the stack |
| `balance.c` | the bracket checker |
| `Makefile` | `make`, `make test`, `make memcheck`, `make clean` |
| `tests/test_istack.c` | unit tests for the stack |
| `regress.sh`, `inputs/`, `expected/` | the regression test for `balance` |
| `AI_USAGE.md` | how AI tools were used |
