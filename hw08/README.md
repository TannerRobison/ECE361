# ECE 361 Homework 8: bst, a binary search tree ported from TutorialsPoint

Tanner Robison, Fall 2026.

`bst` is TutorialsPoint's `BinarySearchTree.c` turned into a small ADT. Each tree is an opaque
`bst_t` with its own root, and nothing is global. Search no longer prints, and destroy frees every
node. `treestats` uses the tree to show how insertion order changes the tree's height.

## Build and run

```sh
make                              # builds ./treestats, with no warnings
./treestats < inputs/seven.txt    # n 7, height 3
make clean                        # removes everything the build produced
```

`treestats` reads integers from standard input until the end of the input. It inserts them in
that order and prints exactly one line to standard output.

| Result | Output | Exit status |
| --- | --- | --- |
| some numbers | `n 7, height 3` | 0 |
| no numbers | `empty tree` | 0 |
| something that is not a number | `not a number after 4 values` | 1 |

A read error or running out of memory prints a message to standard error instead, with exit
status 1.

## Test

```sh
make test        # the unit tests, then the regression test
make memcheck    # rebuilds everything with -fsanitize=address,undefined, then runs make test
```

`make test` runs `tests/test_bst` and then `sh regress.sh`. If either one fails, `make test`
fails.

**`tests/test_bst`** has 46 tests. It prints `PASS` or `FAIL` for each one, then a summary, and
exits 1 if any failed.

| Group | What it checks |
| --- | --- |
| an empty tree | size 0, height 0; contains returns false in 0 visits (**the input that crashed**) |
| one key | size 1, height 1; found in 1 visit, a missing key in 1 visit |
| the original's seven keys | 27 14 35 10 19 31 42: size 7, height 3; 31 found in 3 visits, 15 not found in 3, 27 found in 1, every key found |
| a duplicate is kept | 5 inserted twice: size 2, height 2, 5 found |
| keys in increasing order | 1 to 100: height 100 (a chain); 100 found in 100 visits |
| NULL arguments | insert returns -1; contains returns false with `*visits` set to 0; size and height 0; destroy does nothing |
| destroying a full tree | 2000 nodes (0 to 999, each twice), then destroy; `make memcheck` finds any leak |

**`regress.sh`** runs `./treestats` on every file in `inputs/`, adds `exit status N` as a last
line, and `diff`s that against the file of the same name in `expected/`.

| Input | What it covers |
| --- | --- |
| `seven.txt` | the original's seven keys: `n 7, height 3` |
| `empty.txt` | an empty file: `empty tree` |
| `not_a_number.txt` | `1 2 3 4 x 5`: `not a number after 4 values`, exit status 1 |
| `duplicate.txt` | `50 30 70 30`: the second 30 goes right of the first, so `n 4, height 3` |
| `increasing.txt` | 1 to 5, one per line: a chain, `n 5, height 5` |

**`make memcheck`** runs `make clean`, then compiles and links everything again with
`-fsanitize=address,undefined -fno-sanitize-recover=all -g`, and runs `make test`. After
`make memcheck` the programs are still built with the sanitizers, so run `make clean && make` to
get a normal build.

## Part 2: the crash

First I ported `search` faithfully as `bst_contains`, with the same
`while (current->data != data)` loop and only the `printf` taken out. Then I wrote the tests. The
test that crashed it is **"contains on an empty tree returns false"** in `test_empty_tree`. It
calls `bst_contains` on a tree straight from `bst_create`, before anything is inserted. Here is
the first line of the `make memcheck` report:

```
bst.c:105:16: runtime error: member access within null pointer of type 'const struct node'
```

Line 105 was `while (current->data != key)` (with the fix and its comment, the loop is at line 109
now). On an empty tree `current` starts as the NULL root,
and the loop reads `current->data` before anything checks for NULL. UndefinedBehaviorSanitizer
stopped the program there. Without the sanitizers the same test is a segmentation fault (exit
status 139). The original never noticed because its `main` always inserts its seven keys before
the first search, so `root` is never NULL when `search` runs.

**The fix:** the loop now tests `current != NULL &&` before it reads `current->data`. Running off
the bottom of the tree ends the loop, which also replaces the original's "not found" check inside
it. The original's `if(current != NULL)` before its `printf` came too late to help, because
`current->data` had already been read in the `while` condition.

## Part 3: what order does to a tree

```
$ seq 1 1023 | ./treestats
n 1023, height 1023
$ seq 1 1023 | sort -R | ./treestats
n 1023, height 20
```

(The shuffled height changes from run to run; four more runs gave 19, 22, 22 and 22. The best
possible height for 1023 keys is 10.)

Inserted in increasing order, every key goes right of the one before it, so the tree becomes a
chain as tall as its number of keys and a search can take all 1023 visits, like a linked list.
Inserted in a shuffled order, the keys split left and right at every level, so the height stays a
small multiple of log₂ 1023 ≈ 10 (20 in this run), and no search takes more visits than that.

## Design notes

- **`struct bst` and `struct node` are complete only in `bst.c`.** `struct node` is the
  original's, unchanged: `data`, `leftChild` and `rightChild`. `struct bst` replaces the
  original's global `root`, and it also keeps a `count`, so `bst_size` doesn't walk the tree. The
  layout is the same as `struct store` in my project's `store.c`.
- **Each function says in a comment where it came from.** `bst_insert` comes from `insert()` and
  `bst_contains` from `search()`, with the original's names kept: `tempNode`, `current` and
  `parent`. `bst_create`, `bst_size`, `bst_height` and `bst_destroy` are new, because the original
  has only one global tree and never frees it. They follow `store_create`, `store_count`,
  `store_height` and `store_destroy` from the project.
- **An equal key goes right, as in the original.** `insert()` sends a key left only if it is
  smaller (`data < parent->data`), so a duplicate is a new node in the right subtree. A search
  stops at the first copy it reaches.
- **`bst_insert` checks `malloc` before it touches the tree.** The original wrote to `tempNode`
  without checking it. Here a failed `malloc` returns -1 while the tree is still as it was, and
  so does a NULL `t`.
- **Visits count every node compared, found or not.** For 31: 27, 35, 31 is 3 visits. For 15:
  27, 14, 19 is 3 visits, and then the search runs off the tree. The original printed only the
  nodes that didn't match ("Visiting elements: 27 35"), so for a key that is found, `visits` is
  one more than what the original printed.
- **`bst_height` and `bst_destroy` are recursive**, the same as in `store.c`. A chain of n keys
  makes them n calls deep. That is fine for the 1023 keys here.
- **`treestats` destroys its tree in exactly one place.** `main` creates the tree, calls
  `read_and_report`, then destroys the tree and returns the exit status. A known limit:
  `scanf("%d")` doesn't detect a number too large for an `int`.

## Files

| File | What it is |
| --- | --- |
| `BinarySearchTree.c` | the original from TutorialsPoint, via Canvas; not built |
| `bst.h`, `bst.c` | the tree |
| `treestats.c` | reads integers and prints the tree's size and height |
| `Makefile` | `make`, `make test`, `make memcheck`, `make clean` |
| `tests/test_bst.c` | unit tests for the tree |
| `regress.sh`, `inputs/`, `expected/` | the regression test for `treestats` |
| `AI_USAGE.md` | how AI tools were used |
