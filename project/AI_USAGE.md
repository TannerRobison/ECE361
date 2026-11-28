# AI Usage — Project 25, egg incubator

Tanner Robison

## Tools used

**Claude Code (Claude Opus 5.5)**, run from the terminal in `project/`.

## What I used it for

I pulled as much as I could from my own homework, and the project reuses it throughout:

| Project piece | Taken from |
|---|---|
| the store's tree and its tests | HW8 (`bst`) |
| `aux.c`, the event stack | HW7 (`istack`), ported to a struct entry |
| the scenario loader and the replay loop in `main.c` | HW6 (`scenario.c`, `main.c`) |
| `sensor_read` | HW6 (`sensor.c`) |
| the status word's `get_field` and `set_field` | HW1 (`bits.c`) |
| the `check()` test helpers, the test runner and `tests/regress.sh` | HW6 to HW9 |

### The first three modules: written by me, checked with Claude

I wrote `sensor.[ch]`, `fsm.[ch]` (the enums, the transition table and `fsm_step`) and
`store.[ch]` (the tree and `tests/test_store.c`) by hand, during the weeks the term plan sets for
them. I used Claude to check them: to read them against `ASSIGNMENT.md`, build them with the
sanitizers, and run the tests.

### The last two modules: designed by me, coded by Claude

For `aux.[ch]` and `report.[ch]` I kept control of the design and handed the coding to Claude.
The same goes for the code that ties the project together.

Decided by me:

- Every step was planned first. Claude read the project and proposed a plan, and I approved it
  or changed it before any code was written.
- **The stack (S1)** is HW7's `istack`, ported. Each entry is a struct, `{tick, event, from, to}`,
  so `main` can print a readable history.
- **The report (Q6):**
  - The band is inclusive, so exactly 37.0 and 38.0 °C are inside.
  - The output has the `key=value` format, `report: count=5 first=120 last=900`, and
    `report: count=0 (condition never held)` when the condition never held.
  - The report counts every reading, in every state.
- **The scenario loader** goes inside `main.c` and is not a sixth module, so the files stay the
  ones the deliverables table lists.
- **Records:** there is one record per tick, to match one trace line per tick.
- **Rules where the assignment is silent:** I reviewed and approved the decisions in SPEC §9.
- **Requirements Claude had to meet:** everything in `ASSIGNMENT.md`, with code as simple and
  readable as possible, in my style, and never changing `iom361_r4`.
- Every git commit stayed mine.

Written by Claude at my direction:

- `aux.[ch]` and `tests/test_aux.c`.
- `report.[ch]` and `tests/test_report.c`.
- `main.c`, replacing my week-2 stub: the replay loop, the trace line, `--report`, and the
  history printed on exit.
- What `main.c` needed from my modules:
  - in `fsm.[ch]`: `fsm_detect`, the heater and humidifier hysteresis, the status word, and the
    state and event names;
  - in `sensor.[ch]`: `sensor_format_time`.
- `tests/test_fsm.c`, `tests/test_sensor.c` and `tests/regress.sh`.
- `scenarios/`, the eight scenario files and their expected outputs.
- The Makefile rules for the new modules and tests.
- The SPEC.md sections for those parts: §5 to §7, §9 to §11, §15 and §16. Claude also drafted the
  §2 paragraph and the §13 answer at my direction, and I edited them.
- This file.

How the work was checked:

- `make` builds with no warnings with gcc. `make test` builds every test with
  `-fsanitize=address,undefined` and ends with `191 passed, 0 failed`.
- **Scenario outputs:** these were checked by hand against the rules before they were saved,
  because the program generated them. The checks were each turn's timing, which side of each
  threshold is which, and the status bits.
- **The regression test:** Claude broke one line of an expected trace on purpose to show that
  `regress.sh` fails on it, then restored the line.
- **Readability review:** one review agent per module read it for simplicity and readability,
  including my three hand-written modules. They changed comments, names and helpers only. The
  interfaces stayed the same, and so did every output.
- **Requirements audit:** a final review agent audited the whole project against
  `ASSIGNMENT.md`. It found gaps that it fixed:
  - the state machine drawing had TURN in it twice;
  - three of the §9 decisions had no scenario that tested them, so it added `08_turn.txt`;
  - `.gitignore` would have let the test binaries be committed.
- I read the code before committing it. I can explain and change any line of it.

## One thing the model got wrong

The clock unit test checks that one second after 28 February 2027 23:59:59 is 1 March. Claude
wrote the timestamp for 28 February as `1803945599`, but that is 1 March 23:59:59, one day too
late. So the first run of `make test` failed both 28-February checks. Claude checked the value
with `date -u -d @1803945599`, found the mistake was in the test and not in
`sensor_format_time`, and corrected it to `1803859199`.

The requirements audit also found an error in the first SPEC §13 answer about 2038. It claimed
the turn timer would stop turning the eggs. But `now - mark` wraps back to the right small
number, so the turns would most likely continue. What really breaks is the dates and the
report's first and last. The answer was rewritten to say so.
