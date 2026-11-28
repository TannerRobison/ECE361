// unit tests for fsm.c: event detection, the heater and humidifier
//  hysteresis, the status word, the table, and the names.
//  each check prints one PASS or FAIL line; make test counts them.
//  returns 1 if any check failed, 0 otherwise.

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../fsm.h"

static int failures = 0;

// prints PASS or FAIL with a name, and counts the failures
static void check(int ok, const char *name)
{
	if (ok) {
		printf("PASS: %s\n", name);
	} else {
		printf("FAIL: %s\n", name);
		failures++;
	}
}

#define BIT(e) (1u << (e))

// a reading with only the temperature and humidity filled in
static reading_t make_reading(float temp, float rh)
{
	reading_t r = {0};
	r.temp = temp;
	r.humidity = rh;
	return r;
}

// --- fsm_detect ---------------------------------------------------------------

static void test_detect_presses(void)
{
	reading_t r = make_reading(37.5f, 52.0f);

	check(fsm_detect(IDLE, &r, 0x0, 0x0, 0) == BIT(E_NONE),
	      "detect: nothing pressed gives E_NONE");
	check(fsm_detect(IDLE, &r, SW_EGGS_IN, 0x0, 0) == BIT(E_EGGS_IN),
	      "detect: switch 0 pressed gives E_EGGS_IN");
	check(fsm_detect(IDLE, &r, SW_LOCKDOWN_DAY, 0x0, 0) == BIT(E_LOCKDOWN_DAY),
	      "detect: switch 1 pressed gives E_LOCKDOWN_DAY");
	check(fsm_detect(IDLE, &r, SW_HATCH_SEEN, 0x0, 0) == BIT(E_HATCH_SEEN),
	      "detect: switch 2 pressed gives E_HATCH_SEEN");
	check(fsm_detect(IDLE, &r, SW_EGGS_IN, SW_EGGS_IN, 0) == BIT(E_NONE),
	      "detect: a switch held on does not fire again");
	check(fsm_detect(IDLE, &r, 0x0, SW_EGGS_IN, 0) == BIT(E_NONE),
	      "detect: a release is not an event");
	check(fsm_detect(IDLE, &r, 0x7, 0x0, 0)
		      == (BIT(E_EGGS_IN) | BIT(E_LOCKDOWN_DAY) | BIT(E_HATCH_SEEN)),
	      "detect: three presses in one tick give three events");
	check(fsm_detect(IDLE, NULL, SW_EGGS_IN, 0x0, 0) == BIT(E_NONE),
	      "detect: a NULL reading gives E_NONE");
}

static void test_detect_temp(void)
{
	reading_t cold = make_reading(37.1f, 52.0f);
	reading_t warm = make_reading(37.2f, 52.0f);

	check(fsm_detect(WARMUP, &cold, 0, 0, 0) == BIT(E_NONE),
	      "detect: 37.1 in WARMUP does not end it");
	check(fsm_detect(WARMUP, &warm, 0, 0, 0) == BIT(E_TEMP_REACHED),
	      "detect: exactly 37.2 in WARMUP gives E_TEMP_REACHED");
	check(fsm_detect(IDLE, &warm, 0, 0, 0) == BIT(E_NONE),
	      "detect: 37.2 in IDLE gives nothing");
	check(fsm_detect(INCUBATE, &warm, 0, 0, 0) == BIT(E_NONE),
	      "detect: 37.2 in INCUBATE gives nothing");
}

static void test_detect_timer(void)
{
	reading_t r = make_reading(37.5f, 52.0f);

	check(fsm_detect(INCUBATE, &r, 0, 0, TURN_PERIOD - 1) == BIT(E_NONE),
	      "detect: 239 ticks in INCUBATE is not due yet");
	check(fsm_detect(INCUBATE, &r, 0, 0, TURN_PERIOD) == BIT(E_TURN_DUE),
	      "detect: 240 ticks in INCUBATE gives E_TURN_DUE");
	check(fsm_detect(LOCKDOWN, &r, 0, 0, TURN_PERIOD) == BIT(E_NONE),
	      "detect: 240 ticks in LOCKDOWN gives nothing");
	check(fsm_detect(TURN, &r, 0, 0, TURN_LENGTH - 1) == BIT(E_NONE),
	      "detect: 5 ticks in TURN is not done yet");
	check(fsm_detect(TURN, &r, 0, 0, TURN_LENGTH) == BIT(E_TURN_DONE),
	      "detect: 6 ticks in TURN gives E_TURN_DONE");
	check(fsm_detect(TURN, &r, SW_LOCKDOWN_DAY, 0, TURN_LENGTH)
		      == (BIT(E_LOCKDOWN_DAY) | BIT(E_TURN_DONE)),
	      "detect: LOCKDOWN_DAY and the end of a turn in one tick give both");
}

// --- hysteresis ---------------------------------------------------------------

static void test_heater(void)
{
	check(fsm_heater(INCUBATE, 37.1f, false), "heater: 37.1 turns it on");
	check(fsm_heater(INCUBATE, 37.2f, false) == false, "heater: exactly 37.2 off stays off");
	check(fsm_heater(INCUBATE, 37.2f, true), "heater: exactly 37.2 on stays on");
	check(fsm_heater(INCUBATE, 37.7f, true), "heater: 37.7 on stays on");
	check(fsm_heater(INCUBATE, 37.8f, true) == false, "heater: exactly 37.8 turns it off");
	check(fsm_heater(INCUBATE, 37.8f, false) == false, "heater: exactly 37.8 off stays off");
	check(fsm_heater(TURN, 36.0f, false), "heater: heats in TURN");
	check(fsm_heater(WARMUP, 36.0f, false), "heater: heats in WARMUP");
	check(fsm_heater(IDLE, 20.0f, true) == false, "heater: always off in IDLE");
}

static void test_humidifier(void)
{
	check(fsm_humidifier(INCUBATE, 49.9f, false), "humidifier: 49.9 in INCUBATE turns it on");
	check(fsm_humidifier(INCUBATE, 50.0f, false) == false,
	      "humidifier: exactly 50 off stays off");
	check(fsm_humidifier(INCUBATE, 50.0f, true), "humidifier: exactly 50 on stays on");
	check(fsm_humidifier(INCUBATE, 55.0f, true) == false,
	      "humidifier: exactly 55 in INCUBATE turns it off");
	check(fsm_humidifier(LOCKDOWN, 55.0f, false),
	      "humidifier: 55 in LOCKDOWN is below the band: on");
	check(fsm_humidifier(LOCKDOWN, 64.9f, false), "humidifier: 64.9 in LOCKDOWN turns it on");
	check(fsm_humidifier(LOCKDOWN, 65.0f, false) == false,
	      "humidifier: exactly 65 off stays off");
	check(fsm_humidifier(HATCH, 70.0f, true) == false,
	      "humidifier: exactly 70 in HATCH turns it off");
	check(fsm_humidifier(WARMUP, 49.0f, false), "humidifier: WARMUP uses 50 to 55");
	check(fsm_humidifier(TURN, 55.0f, true) == false, "humidifier: TURN uses 50 to 55");
	check(fsm_humidifier(IDLE, 10.0f, true) == false, "humidifier: always off in IDLE");
}

// --- the status word ------------------------------------------------------------

static void test_status(void)
{
	// every state, with every combination of the four flags
	int ok = 1;
	for (int s = 0; s < N_STATES; s++) {
		for (int flags = 0; flags < 16; flags++) {
			status_t in = {(state_t)s, flags & 1, (flags >> 1) & 1,
				       (flags >> 2) & 1, (flags >> 3) & 1};
			status_t out;
			uint32_t word = status_pack(&in);
			ok = ok && status_unpack(word, &out) == 0
			     && out.state == in.state && out.heater == in.heater
			     && out.humidifier == in.humidifier
			     && out.turner == in.turner && out.turn_due == in.turn_due;
		}
	}
	check(ok, "status: pack then unpack gives back every field, every state");

	status_t all = {HATCH, true, true, true, true};
	check((status_pack(&all) & ~0x7Fu) == 0, "status: unused bits 7 to 31 are 0");
	check(status_pack(&all) == 0x5Fu, "status: HATCH with every flag is 0x5F");

	status_t warm = {WARMUP, true, false, false, false};
	check(status_pack(&warm) == 0x11u, "status: WARMUP with the heater on is 0x11");

	status_t none = {IDLE, false, false, false, false};
	check(status_pack(&none) == 0, "status: IDLE with nothing on is 0");

	status_t kept = {INCUBATE, true, false, true, false};
	check(status_unpack(6u << ST_STATE_POS, &kept) == -1 && kept.state == INCUBATE,
	      "status: unpack rejects state 6 and leaves *st alone");
	check(status_unpack(7u << ST_STATE_POS, &kept) == -1,
	      "status: unpack rejects state 7");
	check(status_unpack(0, NULL) == -1, "status: unpack with a NULL st returns -1");
	check(status_pack(NULL) == 0, "status: pack of NULL is 0");
}

// --- the table and the names ----------------------------------------------------

static void test_step(void)
{
	action_t a;
	check(fsm_step(IDLE, E_EGGS_IN, &a) == WARMUP && a == A_NONE,
	      "step: IDLE + E_EGGS_IN goes to WARMUP");
	check(fsm_step(WARMUP, E_TEMP_REACHED, &a) == INCUBATE && a == A_START_TIMER,
	      "step: WARMUP + E_TEMP_REACHED goes to INCUBATE and starts the timer");
	check(fsm_step(INCUBATE, E_TURN_DUE, &a) == TURN && a == A_START_TURN,
	      "step: INCUBATE + E_TURN_DUE starts a turn");
	check(fsm_step(TURN, E_LOCKDOWN_DAY, &a) == LOCKDOWN && a == A_STOP_TURN,
	      "step: LOCKDOWN_DAY during TURN stops the turn");
	check(fsm_step(TURN, E_HATCH_SEEN, &a) == HATCH && a == A_STOP_TURN,
	      "step: HATCH_SEEN during TURN stops the turn and goes to HATCH");
	check(fsm_step(TURN, E_TURN_DONE, &a) == INCUBATE && a == A_STOP_TURN,
	      "step: TURN + E_TURN_DONE goes back to INCUBATE and stops the turn");
	check(fsm_step(HATCH, E_EGGS_IN, &a) == IDLE, "step: HATCH + E_EGGS_IN goes to IDLE");
	check(fsm_step(WARMUP, E_LOCKDOWN_DAY, &a) == WARMUP && a == A_NONE,
	      "step: a press that means nothing is ignored");

	// no cell in the table was left out
	int ok = 1;
	for (int s = 0; s < N_STATES; s++) {
		for (int e = 0; e < N_EVENTS; e++) {
			ok = ok && transition_table[s][e].action != A_UNDEFINED;
		}
	}
	check(ok, "step: every cell in the table is filled in");

	check(fsm_step(N_STATES, E_NONE, &a) == N_STATES && a == A_UNDEFINED,
	      "step: a state out of range stays put");
}

static void test_names(void)
{
	check(strcmp(fsm_state_name(WARMUP), "WARMUP") == 0, "names: WARMUP");
	check(strcmp(fsm_state_name(N_STATES), "?") == 0, "names: a state out of range is ?");
	check(strcmp(fsm_event_name(E_TURN_DUE), "E_TURN_DUE") == 0, "names: E_TURN_DUE");
	check(strcmp(fsm_event_name(N_EVENTS), "?") == 0, "names: an event out of range is ?");
}

int main(void)
{
	test_detect_presses();
	test_detect_temp();
	test_detect_timer();
	test_heater();
	test_humidifier();
	test_status();
	test_step();
	test_names();
	return failures != 0;
}
