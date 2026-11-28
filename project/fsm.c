#include <stddef.h>
#include <stdint.h>

#include "fsm.h"

// every cell is filled in; a cell left out would be {IDLE, A_UNDEFINED}
const transition_t transition_table[N_STATES][N_EVENTS] = {
	[IDLE] = {
		[E_EGGS_IN]      = {WARMUP,   A_NONE},
		[E_LOCKDOWN_DAY] = {IDLE,     A_NONE},
		[E_HATCH_SEEN]   = {IDLE,     A_NONE},
		[E_TURN_DONE]    = {IDLE,     A_NONE},
		[E_TURN_DUE]     = {IDLE,     A_NONE},
		[E_TEMP_REACHED] = {IDLE,     A_NONE},
		[E_NONE]         = {IDLE,     A_NONE},
	},
	[WARMUP] = {
		[E_EGGS_IN]      = {WARMUP,   A_NONE},
		[E_LOCKDOWN_DAY] = {WARMUP,   A_NONE},
		[E_HATCH_SEEN]   = {WARMUP,   A_NONE},
		[E_TURN_DONE]    = {WARMUP,   A_NONE},
		[E_TURN_DUE]     = {WARMUP,   A_NONE},
		[E_TEMP_REACHED] = {INCUBATE, A_START_TIMER},
		[E_NONE]         = {WARMUP,   A_NONE},
	},
	[INCUBATE] = {
		[E_EGGS_IN]      = {INCUBATE, A_NONE},
		[E_LOCKDOWN_DAY] = {LOCKDOWN, A_NONE},
		[E_HATCH_SEEN]   = {HATCH,    A_NONE},
		[E_TURN_DONE]    = {INCUBATE, A_NONE},
		[E_TURN_DUE]     = {TURN,     A_START_TURN},
		[E_TEMP_REACHED] = {INCUBATE, A_NONE},
		[E_NONE]         = {INCUBATE, A_NONE},
	},
	[TURN] = {
		[E_EGGS_IN]      = {TURN,     A_NONE},
		[E_LOCKDOWN_DAY] = {LOCKDOWN, A_STOP_TURN},
		[E_HATCH_SEEN]   = {HATCH,    A_STOP_TURN},
		[E_TURN_DONE]    = {INCUBATE, A_STOP_TURN},
		[E_TURN_DUE]     = {TURN,     A_NONE},
		[E_TEMP_REACHED] = {TURN,     A_NONE},
		[E_NONE]         = {TURN,     A_NONE},
	},
	[LOCKDOWN] = {
		[E_EGGS_IN]      = {LOCKDOWN, A_NONE},
		[E_LOCKDOWN_DAY] = {LOCKDOWN, A_NONE},
		[E_HATCH_SEEN]   = {HATCH,    A_NONE},
		[E_TURN_DONE]    = {LOCKDOWN, A_NONE},
		[E_TURN_DUE]     = {LOCKDOWN, A_NONE},
		[E_TEMP_REACHED] = {LOCKDOWN, A_NONE},
		[E_NONE]         = {LOCKDOWN, A_NONE},
	},
	[HATCH] = {
		[E_EGGS_IN]      = {IDLE,     A_NONE},
		[E_LOCKDOWN_DAY] = {HATCH,    A_NONE},
		[E_HATCH_SEEN]   = {HATCH,    A_NONE},
		[E_TURN_DONE]    = {HATCH,    A_NONE},
		[E_TURN_DUE]     = {HATCH,    A_NONE},
		[E_TEMP_REACHED] = {HATCH,    A_NONE},
		[E_NONE]         = {HATCH,    A_NONE},
	},
};

state_t fsm_step(state_t s, event_t e, action_t *action)
{
	// a state or event out of range is not in the table: stay put
	if (s < 0 || s >= N_STATES || e < 0 || e >= N_EVENTS) {
		if (action != NULL) {
			*action = A_UNDEFINED;
		}
		return s;
	}

	transition_t t = transition_table[s][e];
	if (action != NULL) {
		*action = t.action;
	}
	return t.next;
}

uint32_t fsm_detect(state_t s, const reading_t *r, uint32_t sw_now,
		    uint32_t sw_before, long elapsed)
{
	if (r == NULL) {
		return 1u << E_NONE;
	}

	uint32_t events = 0;

	// a press is a 0 to 1 change; a switch held on fires only once
	uint32_t pressed = sw_now & ~sw_before;
	if (pressed & SW_EGGS_IN) {
		events |= 1u << E_EGGS_IN;
	}
	if (pressed & SW_LOCKDOWN_DAY) {
		events |= 1u << E_LOCKDOWN_DAY;
	}
	if (pressed & SW_HATCH_SEEN) {
		events |= 1u << E_HATCH_SEEN;
	}

	// the reading and the timer only mean something in some states
	if (s == WARMUP && r->temp >= WARMUP_ENDS_AT) {
		events |= 1u << E_TEMP_REACHED;
	}
	if (s == INCUBATE && elapsed >= TURN_PERIOD) {
		events |= 1u << E_TURN_DUE;
	}
	if (s == TURN && elapsed >= TURN_LENGTH) {
		events |= 1u << E_TURN_DONE;
	}

	if (events == 0) {
		events = 1u << E_NONE;
	}
	return events;
}

// hysteresis: on below low, off at high or above, unchanged in between
static bool hysteresis(float value, float low, float high, bool was_on)
{
	if (value < low) {
		return true;
	}
	if (value >= high) {
		return false;
	}
	return was_on;
}

bool fsm_heater(state_t s, float temp, bool was_on)
{
	if (s == IDLE) {
		return false;
	}
	return hysteresis(temp, HEATER_ON_BELOW, HEATER_OFF_AT, was_on);
}

bool fsm_humidifier(state_t s, float rh, bool was_on)
{
	switch (s) {
	case WARMUP:
	case INCUBATE:
	case TURN:
		return hysteresis(rh, RH_INCUBATE_LOW, RH_INCUBATE_HIGH, was_on);
	case LOCKDOWN:
	case HATCH:
		return hysteresis(rh, RH_LOCKDOWN_LOW, RH_LOCKDOWN_HIGH, was_on);
	default:
		return false;	// IDLE, or not a state
	}
}

// --- the status word, with get_field and set_field from HW1 ----------------

static int check_arguments(int pos, int width)
{
	if (width < 1 || width > 32) {
		return -1;
	}
	if (pos < 0 || pos > 31) {
		return -1;
	}
	if (pos + width > 32) {
		return -1;
	}
	return 0;
}

static uint32_t get_field(uint32_t word, int pos, int width)
{
	if (check_arguments(pos, width)) {
		return 0;
	}
	uint32_t mask = 0xFFFFFFFFu >> (32 - width);
	return (word >> pos) & mask;
}

static uint32_t set_field(uint32_t word, int pos, int width, uint32_t value)
{
	if (check_arguments(pos, width)) {
		return word;
	}
	uint32_t mask = 0xFFFFFFFFu >> (32 - width);
	return (word & ~(mask << pos)) | ((value & mask) << pos);
}

uint32_t status_pack(const status_t *st)
{
	if (st == NULL) {
		return 0;
	}

	// start from 0, so every unused bit stays 0
	uint32_t word = 0;
	word = set_field(word, ST_HEATER_POS, 1, st->heater);
	word = set_field(word, ST_HUMIDIFIER_POS, 1, st->humidifier);
	word = set_field(word, ST_TURNER_POS, 1, st->turner);
	word = set_field(word, ST_TURN_DUE_POS, 1, st->turn_due);

	// a state out of range is packed as 0 (IDLE)
	uint32_t state = 0;
	if (st->state >= 0 && st->state < N_STATES) {
		state = st->state;
	}
	word = set_field(word, ST_STATE_POS, ST_STATE_WIDTH, state);
	return word;
}

int status_unpack(uint32_t word, status_t *st)
{
	if (st == NULL) {
		return -1;
	}

	// 3 bits hold 0 to 7, but only 0 to 5 are states
	uint32_t state = get_field(word, ST_STATE_POS, ST_STATE_WIDTH);
	if (state >= N_STATES) {
		return -1;
	}

	st->state = (state_t)state;
	st->heater = get_field(word, ST_HEATER_POS, 1);
	st->humidifier = get_field(word, ST_HUMIDIFIER_POS, 1);
	st->turner = get_field(word, ST_TURNER_POS, 1);
	st->turn_due = get_field(word, ST_TURN_DUE_POS, 1);
	return 0;
}

const char *fsm_state_name(state_t s)
{
	static const char *const names[N_STATES] = {
		[IDLE]     = "IDLE",
		[WARMUP]   = "WARMUP",
		[INCUBATE] = "INCUBATE",
		[TURN]     = "TURN",
		[LOCKDOWN] = "LOCKDOWN",
		[HATCH]    = "HATCH",
	};
	if (s < 0 || s >= N_STATES) {
		return "?";
	}
	return names[s];
}

const char *fsm_event_name(event_t e)
{
	static const char *const names[N_EVENTS] = {
		[E_EGGS_IN]      = "E_EGGS_IN",
		[E_LOCKDOWN_DAY] = "E_LOCKDOWN_DAY",
		[E_HATCH_SEEN]   = "E_HATCH_SEEN",
		[E_TURN_DONE]    = "E_TURN_DONE",
		[E_TURN_DUE]     = "E_TURN_DUE",
		[E_TEMP_REACHED] = "E_TEMP_REACHED",
		[E_NONE]         = "E_NONE",
	};
	if (e < 0 || e >= N_EVENTS) {
		return "?";
	}
	return names[e];
}
