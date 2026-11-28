// main.c: the egg incubator. ECE 361, Fall 2026, project 25. Tanner Robison.
//
// ./incubator scenario.txt              replays the scenario, one trace line
//                                       per tick, then the event history
// ./incubator scenario.txt --report     replays it and prints only the report
//
// main owns the clock, the hardware and the replay: it reads the sensor and
// the switches, asks fsm.c which events fired, steps the state machine,
// carries out the actions, and writes the LEDs, the store and the stack.

#include <ctype.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "aux.h"
#include "fsm.h"
#include "iom361_r4.h"
#include "report.h"
#include "sensor.h"
#include "store.h"

#define NUM_SWITCHES 3
#define NUM_LEDS     3
#define HISTORY_SHOWN 10   // events printed from the stack on exit

// --- the scenario file, ported from HW6 scenario.c ---------------------------
//
// A scenario is the script of what the world does: the start time, then
//  lines that say "from this tick on, the sensor reads this and the switches
//  are in this position". Between lines the values hold.

#define SCENARIO_MAX_LINES 1000
#define LINE_LEN 256

// one data line of a scenario file
typedef struct {
	long tick;          // seconds since the start
	float temp;         // temperature, degrees C
	float humidity;     // relative humidity, %
	uint32_t switches;  // the switch register
} scenario_line_t;

// a whole scenario, in a fixed-size array: no malloc
typedef struct {
	time_t start;                                // Unix timestamp of tick 0
	int count;                                   // data lines used
	scenario_line_t lines[SCENARIO_MAX_LINES];   // in increasing tick order
} scenario_t;

// static: about 16 KB, kept off the stack
static scenario_t scenario;

// returns 1 if line holds only whitespace
static int is_blank(const char *line)
{
	for (; *line != '\0'; line++) {
		if (!isspace((unsigned char)*line)) {
			return 0;
		}
	}
	return 1;
}

// reads a scenario from fp into *s. Comments (# to the end of the line) and
//  blank lines are skipped. The first other line must be "start <timestamp>";
//  every line after it must be "tick temp rh switches", with the switches in
//  hexadecimal and the ticks increasing.
//  Returns 0, or the number (from 1) of the first wrong line. A missing start
//  line or no data lines is reported as the line after the last one.
//  On failure the contents of *s are undefined
static int scenario_load(FILE *fp, scenario_t *s)
{
	if (fp == NULL || s == NULL) {
		return -1;
	}

	char buf[LINE_LEN];
	int lineno = 0;
	int have_start = 0;
	s->count = 0;

	while (fgets(buf, sizeof buf, fp) != NULL) {
		lineno++;

		// a line that didn't fit in buf has no newline (unless it's the last)
		if (strchr(buf, '\n') == NULL && !feof(fp)) {
			return lineno;
		}

		// cut off a comment, then skip what's left if it's blank
		char *hash = strchr(buf, '#');
		if (hash != NULL) {
			*hash = '\0';
		}
		if (is_blank(buf)) {
			continue;
		}

		// %n stores how many characters were used, so buf[used] must be
		//  the end of the line: anything left over is an extra field
		int used = 0;

		// the first line that is not a comment gives the start time
		if (!have_start) {
			long long start;
			if (sscanf(buf, " start %lld %n", &start, &used) != 1
			    || buf[used] != '\0') {
				return lineno;
			}
			s->start = (time_t)start;
			have_start = 1;
			continue;
		}

		// every line after it: tick temp rh switches
		if (s->count == SCENARIO_MAX_LINES) {
			return lineno;
		}
		scenario_line_t ln;
		if (sscanf(buf, " %ld %f %f %" SCNx32 " %n",
			   &ln.tick, &ln.temp, &ln.humidity, &ln.switches, &used) != 4
		    || buf[used] != '\0') {
			return lineno; // a missing, extra, or malformed field
		}

		// ticks start at 0 or later and must increase
		if (ln.tick < 0) {
			return lineno;
		}
		if (s->count > 0 && ln.tick <= s->lines[s->count - 1].tick) {
			return lineno;
		}

		s->lines[s->count] = ln;
		s->count++;
	}

	// no start line, or nothing after it
	if (!have_start || s->count == 0) {
		return lineno + 1;
	}

	return 0;
}

// returns the line in force at tick: the last line whose tick is <= tick,
//  or NULL if tick comes before the first line
static const scenario_line_t *scenario_at(const scenario_t *s, long tick)
{
	if (s == NULL) {
		return NULL;
	}

	// lines are in increasing tick order: walk forward until the next line
	//  starts after tick. The last one passed is in force
	const scenario_line_t *in_force = NULL;
	for (int i = 0; i < s->count; i++) {
		if (s->lines[i].tick > tick) {
			break;
		}
		in_force = &s->lines[i];
	}
	return in_force;
}

// returns the tick of the last line, or -1 if there are no lines
static long scenario_last_tick(const scenario_t *s)
{
	if (s == NULL || s->count == 0) {
		return -1;
	}
	return s->lines[s->count - 1].tick;
}

// --- the device ---------------------------------------------------------------

// the RGB LED shows the state (SPEC.md section 11)
static const uint8_t state_rgb[N_STATES][3] = {
	[IDLE]     = { 32,  32,  32},	// grey
	[WARMUP]   = {255,  64,   0},	// orange
	[INCUBATE] = {  0, 255,   0},	// green
	[TURN]     = {  0,   0, 255},	// blue
	[LOCKDOWN] = {160,   0, 255},	// purple
	[HATCH]    = {255, 255,   0},	// yellow
};

// the device: where it reads and writes, and what main keeps from one tick
//  to the next
typedef struct {
	uint32_t *base;       // the iom361 registers
	store_t *store;       // one record per tick
	aux_t *history;       // every change of state

	state_t state;
	bool heater;
	bool humidifier;
	bool turner;
	time_t mark;          // when the last timer action ran
	uint32_t before;      // the switch register on the last tick
} device_t;

// what one tick shows on its trace line
typedef struct {
	reading_t reading;
	uint32_t leds;        // the LED register, read back after the write
	uint32_t status;      // the status word
} trace_t;

// steps the state machine once per event in events, in priority order, each
//  from the state the last step left, and carries out each action.
//  returns 0, or -1 if a push fails (a message has gone to stderr)
static int step_events(device_t *d, uint32_t events, long tick, time_t now)
{
	for (int e = 0; e < E_NONE; e++) {
		if ((events & (1u << e)) == 0) {
			continue;
		}

		state_t from = d->state;
		action_t action;
		d->state = fsm_step(from, (event_t)e, &action);

		switch (action) {
		case A_START_TIMER:
			d->mark = now;
			break;
		case A_START_TURN:
			d->mark = now;
			d->turner = true;
			break;
		case A_STOP_TURN:
			d->mark = now;
			d->turner = false;
			break;
		default:
			break;
		}

		// the history holds every change of state, turns included
		if (from != d->state) {
			aux_event_t entry = {(uint32_t)tick, (event_t)e, from, d->state};
			if (aux_push(d->history, &entry) != 0) {
				fprintf(stderr, "tick %ld: out of memory for the history\n", tick);
				return -1;
			}
		}
	}
	return 0;
}

// writes the outputs to the LEDs and the state's color to the RGB LED, then
//  reads the LEDs back into *leds for the trace.
//  returns 0, or -1 if a register access fails (a message has gone to stderr)
static int write_leds(const device_t *d, long tick, uint32_t *leds)
{
	int rc = 0;

	uint32_t want = (d->heater ? 0x1u : 0) | (d->humidifier ? 0x2u : 0)
		      | (d->turner ? 0x4u : 0);
	iom361_writeReg(d->base, LEDS_REG, want, &rc);
	if (rc != 0) {
		fprintf(stderr, "tick %ld: LED write failed: %d\n", tick, rc);
		return -1;
	}
	const uint8_t *rgb = state_rgb[d->state];
	iom361_writeReg(d->base, RGB_LED_REG, build_rgb_reg(1, rgb[0], rgb[1], rgb[2]), &rc);
	if (rc != 0) {
		fprintf(stderr, "tick %ld: RGB write failed: %d\n", tick, rc);
		return -1;
	}
	*leds = iom361_readReg(d->base, LEDS_REG, &rc);
	if (rc != 0) {
		fprintf(stderr, "tick %ld: LED read failed: %d\n", tick, rc);
		return -1;
	}
	return 0;
}

// runs one tick of the device at time now: reads the sensor and the
//  switches, steps the state machine, writes the LEDs, and stores the record.
//  Puts what the trace line shows in *out.
//  returns 0, or -1 if a register access or a push fails (a message has
//  gone to stderr)
static int tick_once(device_t *d, long tick, time_t now, trace_t *out)
{
	int rc = 0;

	// read the sensor and the switches through the registers
	if (sensor_read(d->base, now, &out->reading) != 0) {
		fprintf(stderr, "tick %ld: sensor_read failed\n", tick);
		return -1;
	}
	uint32_t switches = iom361_readReg(d->base, SWITCHES_REG, &rc);
	if (rc != 0) {
		fprintf(stderr, "tick %ld: switch read failed: %d\n", tick, rc);
		return -1;
	}

	// the events are found once, from the state at the start of the tick
	const reading_t *r = &out->reading;
	uint32_t events = fsm_detect(d->state, r, switches, d->before,
				     (long)(now - d->mark));
	d->before = switches;

	if (step_events(d, events, tick, now) != 0) {
		return -1;
	}

	// the heater and the humidifier hold their set points in the new state
	d->heater = fsm_heater(d->state, r->temp, d->heater);
	d->humidifier = fsm_humidifier(d->state, r->humidity, d->humidifier);

	if (write_leds(d, tick, &out->leds) != 0) {
		return -1;
	}

	// pack the status word and store the record
	status_t st = {d->state, d->heater, d->humidifier, d->turner,
		       (events & (1u << E_TURN_DUE)) != 0};
	out->status = status_pack(&st);

	record_t record = {*r, d->state, out->status};
	if (store_insert(d->store, &record) != 0) {
		fprintf(stderr, "tick %ld: out of memory for the store\n", tick);
		return -1;
	}
	return 0;
}

// prints the last HISTORY_SHOWN events from the stack, newest first
static void print_history(const aux_t *history)
{
	aux_event_t recent[HISTORY_SHOWN];
	size_t n = aux_recent(history, recent, HISTORY_SHOWN);

	printf("history: last %zu of %zu events\n", n, aux_count(history));
	for (size_t i = 0; i < n; i++) {
		printf("  tick %" PRIu32 " %s -%s-> %s\n", recent[i].tick,
		       fsm_state_name(recent[i].from),
		       fsm_event_name(recent[i].event),
		       fsm_state_name(recent[i].to));
	}
}

int main(int argc, char *argv[])
{
	// ./incubator scenario.txt [--report]
	bool report_only = false;
	if (argc == 3 && strcmp(argv[2], "--report") == 0) {
		report_only = true;
	} else if (argc != 2) {
		fprintf(stderr, "usage: %s scenario.txt [--report]\n", argv[0]);
		return 1;
	}

	// load the scenario
	FILE *fp = fopen(argv[1], "r");
	if (fp == NULL) {
		perror(argv[1]);
		return 1;
	}
	int bad_line = scenario_load(fp, &scenario);
	fclose(fp);
	if (bad_line != 0) {
		fprintf(stderr, "%s: line %d: not a valid scenario line\n",
			argv[1], bad_line);
		return 1;
	}

	// set up the I/O module: 3 switches, 3 LEDs, no LED display, so the
	//  trace is not mixed with it
	int rc = 0;
	uint32_t *base = iom361_initialize(NUM_SWITCHES, NUM_LEDS, &rc);
	if (base == NULL || rc != 0) {
		fprintf(stderr, "iom361_initialize failed: %d\n", rc);
		return 1;
	}
	iom361_set_display(false);

	// IDLE with everything off; the switches start at 0 after
	//  iom361_initialize
	device_t d = {
		.base = base,
		.store = store_create(),
		.history = aux_create(),
		.state = IDLE,
		.mark = scenario.start,
	};
	int status_code = 1;
	if (d.store == NULL || d.history == NULL) {
		fprintf(stderr, "out of memory\n");
		goto cleanup;
	}

	long last = scenario_last_tick(&scenario);
	for (long tick = 0; tick <= last; tick++) {
		// set the world from the line in force. Before the first line
		//  there is none, and the world keeps what it has
		const scenario_line_t *line = scenario_at(&scenario, tick);
		if (line != NULL) {
			_iom361_set_sensor1(line->temp, line->humidity);
			_iom361_set_switches(line->switches);
		}

		// the clock: one second per tick
		time_t now = scenario.start + (time_t)tick;

		trace_t t;
		if (tick_once(&d, tick, now, &t) != 0) {
			goto cleanup;
		}

		if (!report_only) {
			char when[32];
			if (sensor_format_time(t.reading.time, when, sizeof when) != 0) {
				fprintf(stderr, "tick %ld: can't format the time\n", tick);
				goto cleanup;
			}
			printf("%s state=%s temp=%.1f rh=%.1f leds=0x%" PRIx32
			       " status=0x%08" PRIx32 "\n",
			       when, fsm_state_name(d.state), t.reading.temp,
			       t.reading.humidity, t.leds, t.status);
		}
	}

	if (report_only) {
		report_t rep;
		report_compute(d.store, &rep);
		report_print(stdout, &rep, scenario.start);
	} else {
		print_history(d.history);
	}
	status_code = 0;

cleanup:
	// both accept NULL, so this is safe however far setup got
	store_destroy(d.store);
	aux_destroy(d.history);
	return status_code;
}
