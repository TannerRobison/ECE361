#ifndef FSM_H
#define FSM_H

#include <stdbool.h>
#include <stdint.h>

#include "sensor.h"

typedef enum { IDLE, WARMUP, INCUBATE, TURN, LOCKDOWN, HATCH, N_STATES } state_t;

// events, listed in order of priority, highest first
typedef enum {
	E_EGGS_IN,
	E_LOCKDOWN_DAY,
	E_HATCH_SEEN,
	E_TURN_DONE,
	E_TURN_DUE,
	E_TEMP_REACHED,
	E_NONE,		// nothing fired this tick
	N_EVENTS
} event_t;

typedef enum {
	A_UNDEFINED,	// 0: a cell left out of the table shows up as this
	A_NONE,
	A_START_TIMER,	// start the TURN_PERIOD count
	A_START_TURN,	// TURNER on, remember the tick TURN began
	A_STOP_TURN,	// TURNER off, restart the TURN_PERIOD count
	N_ACTIONS
} action_t;

typedef struct {
	state_t next;
	action_t action;
} transition_t;

// transition table: transition_table[s][e] is the next state and action to take
extern const transition_t transition_table[N_STATES][N_EVENTS];

// one step of the state machine: looks up transition_table[s][e], stores its
//  action in *action, and returns the next state. If s or e is out of range,
//  stores A_UNDEFINED and returns s unchanged. action may be NULL
state_t fsm_step(state_t s, event_t e, action_t *action);

// --- the thresholds of the operating rules --------------------------------

#define HEATER_ON_BELOW   37.2f   // rule 1: heater on below this
#define HEATER_OFF_AT     37.8f   // rule 1: heater off at or above this
#define WARMUP_ENDS_AT    37.2f   // rule 1: WARMUP ends at or above this
#define RH_INCUBATE_LOW   50.0f   // rule 2: humidifier on below this...
#define RH_INCUBATE_HIGH  55.0f   //  ...and off at or above this
#define RH_LOCKDOWN_LOW   65.0f   // the same in LOCKDOWN and HATCH
#define RH_LOCKDOWN_HIGH  70.0f
#define TURN_PERIOD       240     // rule 3: ticks in INCUBATE between turns
#define TURN_LENGTH       6       // rule 3: ticks in TURN

// bits of the switch register
#define SW_EGGS_IN       0x1u
#define SW_LOCKDOWN_DAY  0x2u
#define SW_HATCH_SEEN    0x4u

// turns a reading and the switch register into the events that fired this
//  tick, one bit per event: bit e is set if event e fired. A press is a
//  switch bit that went from 0 in sw_before to 1 in sw_now. elapsed is the
//  number of ticks since the last timer action (A_START_TIMER, A_START_TURN
//  or A_STOP_TURN). Returns 1u << E_NONE if nothing fired, and the same if r
//  is NULL.
//  E_TEMP_REACHED fires in WARMUP at temp >= WARMUP_ENDS_AT,
//  E_TURN_DUE in INCUBATE at elapsed >= TURN_PERIOD, and
//  E_TURN_DONE in TURN at elapsed >= TURN_LENGTH.
uint32_t fsm_detect(state_t s, const reading_t *r, uint32_t sw_now,
		    uint32_t sw_before, long elapsed);

// returns whether the heater is on after this reading: always off in IDLE;
//  on below HEATER_ON_BELOW, off at HEATER_OFF_AT or above, and was_on in
//  between, so it does not chatter
bool fsm_heater(state_t s, float temp, bool was_on);

// returns whether the humidifier is on after this reading: always off in
//  IDLE; otherwise on below the bottom of the state's band, off at its top or
//  above, and was_on in between. WARMUP, INCUBATE and TURN use 50 to 55 %RH;
//  LOCKDOWN and HATCH use 65 to 70 %RH
bool fsm_humidifier(state_t s, float rh, bool was_on);

// --- the status word ------------------------------------------------------
//
// bit  0     HEATER
// bit  1     HUMIDIFIER
// bit  2     TURNER
// bit  3     turn due: E_TURN_DUE fired this tick
// bits 4..6  the state, as its state_t value
// bits 7..31 always 0
//
// So the low 3 bits are the LED register.

#define ST_HEATER_POS      0
#define ST_HUMIDIFIER_POS  1
#define ST_TURNER_POS      2
#define ST_TURN_DUE_POS    3
#define ST_STATE_POS       4
#define ST_STATE_WIDTH     3

typedef struct {
	state_t state;
	bool heater;
	bool humidifier;
	bool turner;
	bool turn_due;
} status_t;

// returns the status word for *st; 0 if st is NULL. A state out of range is
//  packed as 0 (IDLE)
uint32_t status_pack(const status_t *st);

// unpacks word into *st.
//  returns 0, or -1 if st is NULL or the state field is not a state: then
//  *st is unchanged
int status_unpack(uint32_t word, status_t *st);

// returns the name of a state or an event, as in the enums ("WARMUP",
//  "E_TURN_DUE"); "?" if it is out of range
const char *fsm_state_name(state_t s);
const char *fsm_event_name(event_t e);

#endif
