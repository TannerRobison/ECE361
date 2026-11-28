# ECE 361 Fall 2026 project 25: Egg incubator, specification

Tanner Robison, Fall 2026.

This file says what my device does where `ASSIGNMENT.md` leaves the choice to me. Open items are
marked `TODO (week N):`, where N is the week in the term plan when that piece lands.
`grep -n TODO SPEC.md` lists what is still open.

## 1. Device

Project 25, device type A (climate regulator). Key K4, second structure S1, report Q6.

The device is an incubator for chicken eggs. It holds temperature and humidity within narrow
limits, turns the eggs regularly, stops turning and raises the humidity for the last days, and
supports the hatch. As a type A device it holds its set points with hysteresis, so the actuators
do not chatter. The readings decide most transitions; the switches are disturbances and
overrides.

## 2. States

The states are given by the assignment.

| State | Meaning |
|---|---|
| `IDLE` | no eggs (initial state) |
| `WARMUP` | heating to incubation temperature |
| `INCUBATE` | holding temperature and humidity |
| `TURN` | turner motor running |
| `LOCKDOWN` | no turning, higher humidity |
| `HATCH` | chicks hatching |

**Defending and criticizing the states.** Most of these states earn their place. Each one is a
phase that changes what the device does: IDLE drives nothing, WARMUP heats and only waits for
the temperature, INCUBATE adds the turn timer, LOCKDOWN stops turning and raises the humidity
band, and HATCH keeps that band. Because each phase is its own state, the trace and the RGB LED
show exactly where a batch is. My one real criticism is TURN. It isn't a phase of the batch; it
is a 6-tick activity inside INCUBATE, and making it a state costs three extra transitions out of
it (LOCKDOWN_DAY, HATCH_SEEN and the end of the turn), each of which has to remember to stop the
turner. Modelled instead as an output with its own timer, like the heater, the machine would
have five states and the turner could never be left on by a missed transition. The given states
also leave out two things a real incubator needs. There is no fault state for a failed sensor
or a dangerous temperature, so today a sensor failure just ends the program. And there is no
exit from HATCH; I added EGGS_IN in HATCH, which goes back to IDLE (§9).

## 3. Inputs and outputs

`iom361_initialize(3, 3, &rc)`: 3 switches, 3 LEDs. Switch k and LED k are bit k of their
registers. A **level** switch means something for as long as it is on. A **press** is an event:
each change of its bit from 0 to 1 counts once. All three switches are presses.

| Bit | Switch | Kind | Meaning |
|---|---|---|---|
| 0 | `EGGS_IN` | press | eggs loaded |
| 1 | `LOCKDOWN_DAY` | press | day 18 reached |
| 2 | `HATCH_SEEN` | press | first chick hatched |

| Bit | LED | On means |
|---|---|---|
| 0 | `HEATER` | heater on |
| 1 | `HUMIDIFIER` | humidifier on |
| 2 | `TURNER` | turner motor on |

The RGB LED shows the state, one distinct color per state (section 11).

## 4. Operating rules

1. Hold 37.5 °C in every state but IDLE: heater on below 37.2 °C, off at 37.8 °C. WARMUP ends
   at 37.2 °C.
2. INCUBATE holds 50 to 55 %RH; LOCKDOWN and HATCH hold 65 to 70 %RH. The humidifier turns on
   below the band and off at its top.
3. In INCUBATE, TURN runs every 240 ticks for 6 ticks.

| Threshold | Value | Applies in |
|---|---|---|
| heater on below | 37.2 °C | every state but IDLE |
| heater off at | 37.8 °C | every state but IDLE |
| WARMUP ends at | 37.2 °C | WARMUP |
| humidifier on below / off at | 50 / 55 %RH | INCUBATE |
| humidifier on below / off at | 65 / 70 %RH | LOCKDOWN, HATCH |
| turn period / turn length | 240 / 6 ticks | INCUBATE, TURN |

Readings are rounded to 0.1 °C and 0.1 %RH before they are compared with a threshold, so a
scenario that sets 37.2 reads 37.2.

## 5. Events

`fsm_detect` finds the events once per tick, from the state at the start of the tick, and
returns them as a bitmask. `main` then steps the machine once per event, in this order, which
is the order of `event_t` and its priority. Each step starts from the state the last one left.

| Event | Source | Fires when |
|---|---|---|
| `E_EGGS_IN` | switch 0 | its bit goes from 0 to 1 (a press), in any state |
| `E_LOCKDOWN_DAY` | switch 1 | a press, in any state |
| `E_HATCH_SEEN` | switch 2 | a press, in any state |
| `E_TURN_DONE` | turn timer | in TURN, 6 or more ticks since the turn started |
| `E_TURN_DUE` | turn timer | in INCUBATE, 240 or more ticks since the timer was last set |
| `E_TEMP_REACHED` | reading | in WARMUP, temp ≥ 37.2 °C |
| `E_NONE` | none | nothing else fired; `main` does not step on it |

A switch held on fires once, on the tick it goes on. A release is not an event.

## 6. Transition table

All 42 cells, exactly as in `transition_table` in `fsm.c`, which `tests/test_fsm.c` checks has
no `A_UNDEFINED` cell. The 10 cells in **bold** change the state or run an action; in every
other cell the event is ignored (same state, `A_NONE`). `E_NONE` is in the table so that every
event has a row, but `main` never steps on it.

The actions:

- `A_START_TIMER`: timer mark = now.
- `A_START_TURN`: TURNER on, mark = now.
- `A_STOP_TURN`: TURNER off, mark = now.

| State | Event | Next state | Action |
|---|---|---|---|
| **`IDLE`** | `E_EGGS_IN` | **`WARMUP`** | `A_NONE` |
| `IDLE` | `E_LOCKDOWN_DAY` | `IDLE` | `A_NONE` |
| `IDLE` | `E_HATCH_SEEN` | `IDLE` | `A_NONE` |
| `IDLE` | `E_TURN_DONE` | `IDLE` | `A_NONE` |
| `IDLE` | `E_TURN_DUE` | `IDLE` | `A_NONE` |
| `IDLE` | `E_TEMP_REACHED` | `IDLE` | `A_NONE` |
| `IDLE` | `E_NONE` | `IDLE` | `A_NONE` |
| `WARMUP` | `E_EGGS_IN` | `WARMUP` | `A_NONE` |
| `WARMUP` | `E_LOCKDOWN_DAY` | `WARMUP` | `A_NONE` |
| `WARMUP` | `E_HATCH_SEEN` | `WARMUP` | `A_NONE` |
| `WARMUP` | `E_TURN_DONE` | `WARMUP` | `A_NONE` |
| `WARMUP` | `E_TURN_DUE` | `WARMUP` | `A_NONE` |
| **`WARMUP`** | `E_TEMP_REACHED` | **`INCUBATE`** | `A_START_TIMER` |
| `WARMUP` | `E_NONE` | `WARMUP` | `A_NONE` |
| `INCUBATE` | `E_EGGS_IN` | `INCUBATE` | `A_NONE` |
| **`INCUBATE`** | `E_LOCKDOWN_DAY` | **`LOCKDOWN`** | `A_NONE` |
| **`INCUBATE`** | `E_HATCH_SEEN` | **`HATCH`** | `A_NONE` |
| `INCUBATE` | `E_TURN_DONE` | `INCUBATE` | `A_NONE` |
| **`INCUBATE`** | `E_TURN_DUE` | **`TURN`** | `A_START_TURN` |
| `INCUBATE` | `E_TEMP_REACHED` | `INCUBATE` | `A_NONE` |
| `INCUBATE` | `E_NONE` | `INCUBATE` | `A_NONE` |
| `TURN` | `E_EGGS_IN` | `TURN` | `A_NONE` |
| **`TURN`** | `E_LOCKDOWN_DAY` | **`LOCKDOWN`** | `A_STOP_TURN` |
| **`TURN`** | `E_HATCH_SEEN` | **`HATCH`** | `A_STOP_TURN` |
| **`TURN`** | `E_TURN_DONE` | **`INCUBATE`** | `A_STOP_TURN` |
| `TURN` | `E_TURN_DUE` | `TURN` | `A_NONE` |
| `TURN` | `E_TEMP_REACHED` | `TURN` | `A_NONE` |
| `TURN` | `E_NONE` | `TURN` | `A_NONE` |
| `LOCKDOWN` | `E_EGGS_IN` | `LOCKDOWN` | `A_NONE` |
| `LOCKDOWN` | `E_LOCKDOWN_DAY` | `LOCKDOWN` | `A_NONE` |
| **`LOCKDOWN`** | `E_HATCH_SEEN` | **`HATCH`** | `A_NONE` |
| `LOCKDOWN` | `E_TURN_DONE` | `LOCKDOWN` | `A_NONE` |
| `LOCKDOWN` | `E_TURN_DUE` | `LOCKDOWN` | `A_NONE` |
| `LOCKDOWN` | `E_TEMP_REACHED` | `LOCKDOWN` | `A_NONE` |
| `LOCKDOWN` | `E_NONE` | `LOCKDOWN` | `A_NONE` |
| **`HATCH`** | `E_EGGS_IN` | **`IDLE`** | `A_NONE` |
| `HATCH` | `E_LOCKDOWN_DAY` | `HATCH` | `A_NONE` |
| `HATCH` | `E_HATCH_SEEN` | `HATCH` | `A_NONE` |
| `HATCH` | `E_TURN_DONE` | `HATCH` | `A_NONE` |
| `HATCH` | `E_TURN_DUE` | `HATCH` | `A_NONE` |
| `HATCH` | `E_TEMP_REACHED` | `HATCH` | `A_NONE` |
| `HATCH` | `E_NONE` | `HATCH` | `A_NONE` |

The heater and the humidifier are not in the table. After the steps, `main` sets each from
`fsm_heater` and `fsm_humidifier`, given the new state, the reading, and whether it was on.

## 7. State machine drawing

```
                  +--------+
                  |  IDLE  | <-------------------------------------------+
                  +--------+                                             |
                      |                                                  |
                      | E_EGGS_IN                                        |
                      v                                                  |
                  +--------+                                             |
                  | WARMUP |                                             |
                  +--------+                                             |
                      |                                                  |
                      | E_TEMP_REACHED / START_TIMER                     |
                      v                                                  |
                  +----------+   E_TURN_DUE / START_TURN   +--------+    |
                  | INCUBATE | --------------------------> |  TURN  |    |
                  |          | <-------------------------- |        |    |
                  +----------+   E_TURN_DONE / STOP_TURN   +--------+    |
                    |      |                                 |    |      |
                    |      | E_LOCKDOWN_DAY                  |    |      |
                    |      v                                 |    |      |
                    |  +----------+                          |    |      |
                    |  | LOCKDOWN | <------------------------+    |      |
       E_HATCH_SEEN |  +----------+  E_LOCKDOWN_DAY / STOP_TURN   |      |
                    |      |                                      |      |
                    |      | E_HATCH_SEEN                         |      |
                    |      v                                      |      |
                    |  +----------+                               |      |
                    +->|  HATCH   | <-----------------------------+      |
                       +----------+  E_HATCH_SEEN / STOP_TURN            |
                           |                                             |
                           | E_EGGS_IN                                   |
                           +---------------------------------------------+
```

Put simply: IDLE → WARMUP → INCUBATE ⇄ TURN, then on to LOCKDOWN → HATCH → IDLE. INCUBATE and
TURN can go straight to HATCH, and every move out of TURN stops the turner.

## 8. Where event detection lives

The code that turns a reading and the switch register into events lives in `fsm.c`, next to the
transition table and `fsm_step`. It is one function that takes the current state, the reading,
the switch register for this tick and the last one, and the turn timer, and returns the set of
events that fired as a bitmask, one bit per `event_t`. `main` then steps the state machine once
for each event in the set, in enum order, which is priority order.

I put it there for four reasons:

1. **An event's meaning belongs with the table that uses it.** What `E_TEMP_REACHED` means
   (37.2 °C), what makes a press (a 0 to 1 change), and when `E_TURN_DUE` and `E_TURN_DONE`
   fire (240 and 6 ticks) are part of the state machine's definition, just like the
   `event_t` enum and the table. With all of them in `fsm.c`, changing an event means
   changing one file, and the table can be read with the definition of every event beside it.
2. **It can be tested on its own.** The function only computes: it reads no registers,
   prints nothing, and keeps no hidden state, because everything it needs is passed in. A unit
   test can feed it any reading, any pair of switch values and any timer value, and check the
   bits that come back, without iom361 and without running `main`. A test cannot call code
   that is buried in the loop in `main.c`.
3. **`main` stays the glue.** `main` owns the clock, the hardware and the replay: it reads the
   sensor and the switches, passes them in, runs `fsm_step`, carries out the actions, and
   writes the LEDs, the store and the stack. It never has to know what any threshold is.
4. **Detection depends on the state.** The turn timer only means something in INCUBATE and
   TURN. Knowledge about states already lives in `fsm.c`.

The cost is that `main` must keep the previous switch register and the turn timer and pass
them in on every tick, and that `fsm.h` includes `sensor.h` for `reading_t`. That include goes
one way only: `sensor.h` never includes `fsm.h`. I accept both, because the alternative, the
same values kept as `static` variables inside `fsm.c`, would make the function give different
answers to the same arguments and make it much harder to test.

## 9. Decisions where a rule was silent

Each decision is tested by a scenario in `scenarios/`; `make test` runs them all through
`tests/regress.sh`.

| Decision | Scenario |
|---|---|
| LOCKDOWN_DAY during TURN (and with HATCH_SEEN on the same tick) | `05_unexpected.txt`, tick 258 |
| LOCKDOWN_DAY on the tick the turn ends | `08_turn.txt`, tick 494 |
| The temperature dropping during TURN, and in INCUBATE | `08_turn.txt`, ticks 244–247 (TURN); `03_thresholds.txt`, ticks 8–9 (INCUBATE) |
| HATCH_SEEN before LOCKDOWN_DAY | `02_growth.txt`, tick 268 (from INCUBATE); `08_turn.txt`, tick 750 (from TURN) |
| Threshold sides | `03_thresholds.txt`, every threshold, from both sides |
| On/off state kept between thresholds | `03_thresholds.txt`, ticks 3–6, 8, 10, 12–13, 16, 18, 20 |
| Humidity in WARMUP and TURN | `04_rule3.txt` (TURN at 52 %RH, humidifier off) |
| Rule 3 timing | `04_rule3.txt`; `01_normal.txt` (turns at 260 and 506) |
| Presses that mean nothing | `05_unexpected.txt`, every switch in every state |
| The way back to IDLE | `02_growth.txt`, ticks 261 and 271; `05_unexpected.txt`, tick 264 |
| Several events in one tick | `05_unexpected.txt`, tick 258 |

- **LOCKDOWN_DAY during TURN:** the turn stops (`A_STOP_TURN`, TURNER off) and the device goes
  to LOCKDOWN. Lockdown means no turning, so a turn in progress is cut short. If the turn ends
  on the same tick, `E_LOCKDOWN_DAY` comes first by priority, so the device goes to LOCKDOWN and
  `E_TURN_DONE` is then ignored there.
- **The temperature dropping during TURN:** the turn goes on, and the heater follows rule 1 as in
  any other state but IDLE. Turning and heating are independent.
- **HATCH_SEEN before LOCKDOWN_DAY:** from INCUBATE or TURN the device goes straight to HATCH
  (stopping the turner from TURN). A chick that has hatched has hatched, and HATCH has the
  higher humidity band, which is what the chick needs.
- **Threshold sides:** the heater turns on at temp < 37.2 and off at temp ≥ 37.8. WARMUP ends
  at temp ≥ 37.2. The humidifier turns on at rh < the bottom of the band and off at rh ≥ its
  top. So at exactly 37.2 the heater keeps its last state and WARMUP ends; at exactly 37.8 it
  turns off; at exactly 50 or 65 the humidifier keeps its last state; at exactly 55 or 70 it
  turns off. "Below" is strict and "at" includes the value, as the rules say it.
  `tests/test_fsm.c` checks every one.
- **Where the on/off state lives:** in `main`, in a `device_t`, one bool each. `main` passes it
  into `fsm_heater`/`fsm_humidifier`, which are pure functions, and stores what comes back.
  The table stays about states only, and the functions can be tested with any value.
- **Humidity in WARMUP and TURN:** both use the INCUBATE band, 50 to 55 %RH. The eggs are in, and
  TURN is part of incubation. In IDLE, every output is off.
- **Rule 3 timing:** there is one timer mark. `A_START_TIMER` (entering INCUBATE from WARMUP),
  `A_START_TURN` and `A_STOP_TURN` each set it to now. `E_TURN_DUE` fires 240 ticks after
  INCUBATE is entered, and `E_TURN_DONE` 6 ticks after TURN is entered. So the count starts
  again after each TURN, and the 6 TURN ticks don't count toward the next 240. A turn starts
  every 246 ticks, and the TURNER LED is on for exactly 6 trace lines.
- **The temperature drops below 37.2 °C in INCUBATE:** the device stays in INCUBATE and the
  heater comes on. WARMUP is only the first heat-up after the eggs go in. Going back to it would
  restart the turn count for a dip that the heater fixes anyway.
- **A press that means nothing in the current state** (EGGS_IN outside IDLE and HATCH,
  LOCKDOWN_DAY in IDLE, WARMUP, LOCKDOWN or HATCH, HATCH_SEEN in IDLE, WARMUP or HATCH) is
  ignored: same state, `A_NONE`, nothing in the history.
- **The way back to IDLE:** EGGS_IN in HATCH goes to IDLE. It means the hatched chicks are out
  and the incubator is reset. A second press then starts a new batch.
- **Several events in one tick:** `fsm_detect` runs once, from the state at the start of the
  tick, and `main` steps once per event in priority order. So EGGS_IN pressed in IDLE at
  37.5 °C goes to WARMUP on that tick, and on to INCUBATE on the next one.

## 10. Status word

One `uint32_t`, packed and unpacked with `get_field` and `set_field` from HW1. Unused bits are 0.

| Field | Width | Position |
|---|---|---|
| `HEATER` | 1 | bit 0 |
| `HUMIDIFIER` | 1 | bit 1 |
| `TURNER` | 1 | bit 2 |
| turn due | 1 | bit 3 |
| state | 3 | bits 4 to 6 |
| unused | 25 | bits 7 to 31, always 0 |

The three output bits are in the same positions as their LEDs, so the low 3 bits of the status
word always equal the LED register. **Turn due** is 1 on the tick `E_TURN_DUE` fired, and 0
otherwise. That is the first tick of each TURN, with one exception: if LOCKDOWN_DAY or
HATCH_SEEN is pressed on the same tick, it comes first by priority, the device leaves INCUBATE,
and no turn starts, but the bit is still 1 on that tick (LOCKDOWN with the humidifier on is then
`0x0000004a`).

The state field holds the `state_t` value: IDLE 0, WARMUP 1, INCUBATE 2, TURN 3, LOCKDOWN 4,
HATCH 5. Values 6 and 7 are not states, and `status_unpack` rejects them. For example, WARMUP
with the heater on is `0x00000011`, and the first tick of a turn, with only the turner on, is
`0x0000003c` (`08_turn.txt`, tick 242). The trace prints the word in lowercase hex.

## 11. RGB colors

| State | Red | Green | Blue | Color |
|---|---|---|---|---|
| `IDLE` | 32 | 32 | 32 | dim grey |
| `WARMUP` | 255 | 64 | 0 | orange |
| `INCUBATE` | 0 | 255 | 0 | green |
| `TURN` | 0 | 0 | 255 | blue |
| `LOCKDOWN` | 160 | 0 | 255 | purple |
| `HATCH` | 255 | 255 | 0 | yellow |

The colors are in `state_rgb` in `main.c`. `main` writes `RGB_LED_REG` with the enable bit set on
every tick.

## 12. Time

The device keeps time as a `time_t`: seconds since the Unix epoch, 1 January 1970, 00:00:00
UTC. The scenario file gives the start time, and the clock advances by one second per tick.
Every reading's timestamp is the start time plus the tick. Timestamps are broken down with
`gmtime()` and printed with `strftime()` as `2026-10-06 08:00:46`. All times are UTC, so a trace
is the same on every computer. Durations in the rules are differences between timestamps, in
seconds.

## 13. The year 2038

A signed 32-bit `time_t` holds at most 2^31 − 1 = 2147483647 seconds, which is
2038-01-19 03:14:07 UTC. One second later the count does not fit. Signed overflow is undefined
behavior in C; in practice the value wraps to −2^31, which is 1901-12-13 20:45:52 UTC.

If `time_t` were 32 bits and a run crossed that second, this device would:

- **Print the wrong dates.** Every trace line after the wrap shows a date in December 1901, 136
  years in the past.
- **Mostly keep working.** The rules only use differences between timestamps, like
  `now - mark` for the turn timer, and on two's-complement hardware those differences wrap back
  to the right small number: one tick before the wrap minus one tick after is still 1. So the
  heater, the humidifier and the turns would most likely go on as before. That is luck, not
  design: the subtraction overflows too, the C standard makes no promise about it, and an
  optimizing compiler is allowed to assume it never happens.
- **Get the report wrong.** `report_compute` picks first and last by comparing raw timestamps.
  A reading after the wrap is negative, so it looks earlier than every reading before it: first
  and last would name the wrong readings.
- **Refuse later scenarios.** A scenario whose start time is after the limit cannot be stored in
  a 32-bit `time_t`. `main` reads it as a `long long` and converts it, which keeps only the low
  32 bits, so the run would start at some date in the past.

On this machine (gcc, Linux, x86-64) `time_t` is 64 bits, which lasts about 292 billion years.

## 14. `record_t` and the store (key K4)

A `record_t` holds the reading, the state at that moment, and the status word.

The store is a binary search tree behind an opaque type, ordered by relative humidity quantized
to 1 %: 45.2 and 45.7 %RH have the same key. That example rules out rounding to the nearest
percent, which would put 45.7 in step 46. The comparison is one function, `record_compare`.

### `record_t`

```c
typedef struct {
	reading_t reading;   /* timestamp (time_t), temperature in °C, humidity in %RH */
	state_t state;       /* the state machine's state at that tick */
	uint32_t status;     /* the status word (section 10) */
} record_t;
```

The store keeps its own copy of each record, so the caller's record can be reused for the next
tick as soon as `store_insert` returns.

### Quantization

The key is the humidity truncated to a whole percent:

```c
key = (int)rh;
```

Casting a float to `int` drops the fraction. Humidity is never negative, so this is the same as
rounding down: 45.2 and 45.7 both give 45, and 45.9 gives 45.

At exactly 46.0 %RH the key is 46: a boundary value starts the step above it, and 46.0 and 46.9
share a key. That holds for real readings, not only in theory: `sensor.c` rounds every reading to
0.1 %RH, and a whole number such as 46.0 is stored exactly in a `float`, so it never comes back as
45.99999.

The truncation is in one private function, `rh_key`, used by both `record_compare` and
`store_find_by_key`, so the two can never disagree about which step a record is in.
`record_compare` returns −1, 0 or 1 when the first record's key is less than, equal to, or greater
than the second's.

### The tree

`store.c` defines two structs that no other file can see. A `struct node` holds one record and
its `left` and `right` pointers. `struct store` holds the `root` pointer and a `count`, so that
`store_count` is O(1) instead of a walk of the whole tree. An empty store has `root == NULL`.

| Operation | How | Cost |
|---|---|---|
| `store_insert` | loop down from the root: left if smaller, right if equal or larger; link at the first `NULL` | O(h) |
| `store_find_by_key` | the same path as insert; after a match, keep going right for duplicates | O(h) |
| `store_walk` | recursive, in order: left subtree, this node, right subtree | O(n) |
| `store_height` | recursive: 0 for `NULL`, else 1 + the taller side | O(n) |
| `store_destroy` | recursive, post-order: both subtrees first, then the node, then the store | O(n) |
| `store_count` | returns the stored count | O(1) |

Here h is the tree's height. An empty tree has height 0, and one record has height 1.

### Duplicate keys: equal keys go right

A record whose key equals a node's key goes into that node's right subtree, exactly as if it were
larger. Every node holds one record, and there is no special case for duplicates in the insert.

I chose this over the other two options:

- **A count in each node** loses information. Every record is a different tick with a different
  timestamp, temperature and state, and the report needs all of them. A count can only say how
  many readings there were, not which ones.
- **A list in each node** keeps every record, but it adds a second structure, with its own
  allocation and its own free, inside every node. That is more code and more ways to leak memory,
  for no gain in what the store can answer.
- **Equal keys go right** keeps every record, needs no extra code, and gives two useful
  properties for free:
  1. All records with the same key are in the right subtree of the first one, never in the
     left, because the insert only ever sends an equal key right. `store_find_by_key` finds the
     first match by the usual search, then keeps going right, and stops at `NULL`.
  2. Records with the same key come out in insertion order, which is timestamp order, from both
     `store_find_by_key` and `store_walk`. That is because each later duplicate is placed further
     right than the earlier ones.

The cost: this device makes many duplicates, because humidity changes slowly and a scenario can
hold one value for hundreds of ticks. Each duplicate goes right of the last, so a long run of
equal keys builds a chain, a tree with one node per level. Keys that only rise, or only fall, do
the same. A chain of n records has height n, so insert and find become O(n), like a linked list,
and the recursive walk, height and destroy go n calls deep. The unit tests show it on purpose:
100 records with the same key, or with keys in increasing order, give height 100.

I accept this. A scenario is a few hundred ticks, so the deepest chain is a few hundred nodes:
fast enough, and nowhere near the stack limit for the recursion. A self-balancing tree (AVL or
red-black) would keep the height near log₂ n, but it would roughly triple the size of `store.c`
and is outside this course.

### Tests

`tests/test_store.c` covers `record_compare` on its own (the same 1 % step, neighboring steps, and
46.0 on a boundary), insert into an empty tree, duplicates found in insertion order, a key that is
not there, the in-order walk, count and height after 1, 2 and 100 inserts, `NULL` arguments, and
destroying an empty tree. `make test` builds it with `-fsanitize=address,undefined`, so a leak or
a use after free fails the run.

## 15. The stack (S1)

The stack holds the event history, most recent on top: every turn and phase change, with its
tick. It is a dynamic array behind an opaque type that starts with room for 8 events and
doubles when it is full. `main` prints the last 10 events on exit.

Each entry is an `aux_event_t`: the tick, the event, and the state before and after. `aux_recent`
copies the newest entries, up to a maximum, into an array the caller owns. `main` calls it with
10, so `main` never frees anything it gets from the stack.

**Why it doubles.** A push into a full array has to copy every entry into a bigger one, so that
one push costs O(n). If the array doubles, the copies over n pushes add up to 8 + 16 + ... + n,
which is less than 2n. That makes a push O(1) amortized, and O(n) only in the worst case, on the
push that reallocs. Growing by a fixed amount instead, say 8 at a time, would copy on every 8th
push and cost O(n) amortized per push, O(n²) for the whole run. The price of doubling is wasted
room: right after a grow, up to half the array is empty. The stack never shrinks, because the
history only grows during a run.

**Compared with a linked-list stack.** A linked list pushes and pops at the head. Push, pop and
peek are all O(1) in the worst case, not just amortized, and it never copies anything. Every
push, though, is a `malloc` that can fail, and every pop is a `free`. Each entry also carries a
next pointer, 8 bytes on a 16-byte entry, and the nodes are scattered in memory instead of sitting
in one block. In the array, pop and peek are O(1) as well, since they only touch the entry at
`count - 1`. Count and is_empty are O(1) in both if the list keeps a counter, and create is O(1) in
both. Destroy is O(1) for the array, two `free`s, but O(n) for the list, one `free` per node.
Reading the newest k entries is O(k) in both, because the newest entries sit at the head of the
list and the top of the array.
I chose the array. The device pushes a few hundred events per run at most, so a rare O(n) copy
doesn't matter. One allocation that grows a handful of times is simpler to get right, and to
check for leaks, than one allocation per event.

## 16. The report (Q6)

The report gives the first and the last tick at which the temperature was outside 37.0 to
38.0 °C, and the total number of such readings. If the condition never held, it reports nothing
and says so. It reads the store through `store.h` only.

**Definition.** The band is inclusive: a reading is inside it when 37.0 ≤ temp ≤ 38.0 °C, so a
reading of exactly 37.0 or exactly 38.0 °C is inside and is not counted. A reading is outside
when temp < 37.0 or temp > 38.0. Both edges are exact in a `float`, and `sensor_read` rounds to
0.1 °C, so the comparison never falls between two values. 36.9 and 38.1 are the closest readings
that count.

- **count**: the number of records in the store that are outside the band.
- **first**: the tick of the earliest of them. A tick is the record's timestamp minus the start
  time from the scenario file.
- **last**: the tick of the latest of them. If the condition held only once, first and last are
  the same tick.

**Which readings count: all of them.** The store holds one record per tick, in every state, and
the report counts every one of them, IDLE and WARMUP included. The report answers "when was
the air in the incubator outside the band?", which is a fact about the reading, not about the
state. A cold start therefore counts: in `01_normal.txt` the incubator starts at 36.0 °C and
reaches 37.5 °C at tick 20, so its report is `report: count=20 first=0 last=19`, and every one
of those readings is from IDLE or WARMUP. A report of only the regulated states would need one
more test in the callback, on `record->state`, which the record already holds.

`report_compute` visits every record with `store_walk`. The tree is ordered by humidity, not by
time, so the walk does not visit records in time order. First and last are therefore the smallest
and the largest timestamp among the records outside the band, not the first and the last record
the walk reaches. The unit test for "outside at the first and the last reading" inserts records
whose humidity falls as time goes on, so a report that got this wrong would fail it.

**Output.** Exactly one line, in the `key=value` style of the trace:

```
report: count=5 first=120 last=900
```

and, when the condition never held:

```
report: count=0 (condition never held)
```

**Tests.** `tests/test_report.c` covers an empty store, a run where the condition never holds,
holds once, and holds at the first and the last reading, and both edges of the band. Three
scenarios, each at least 30 readings and replayed with `--report`, cover the same special cases
end to end: `06_report.txt` (outside at the first and the last reading, both edges inside, 8
readings outside, `count=8 first=0 last=39`), `06_report_once.txt` (outside once, at tick 17,
so first and last are the same tick), and `06_report_never.txt` (never outside, though the
temperature sits on both edges).
