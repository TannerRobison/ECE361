// unit tests for sensor.c: the conversion through iom361's registers, and
//  the clock.
//  each check prints one PASS or FAIL line; make test counts them.
//  returns 1 if any check failed, 0 otherwise.

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "../fsm.h"
#include "../iom361_r4.h"
#include "../sensor.h"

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

// --- the conversion -------------------------------------------------------------

// sets the sensor to temp and rh, reads it back, and returns 0 if it worked
static int read_at(uint32_t *base, float temp, float rh, reading_t *r)
{
	_iom361_set_sensor1(temp, rh);
	return sensor_read(base, 1000, r);
}

static void test_conversion(uint32_t *base)
{
	reading_t r;

	check(read_at(base, 0.0f, 50.0f, &r) == 0 && r.temp == 0.0f,
	      "sensor: 0 C reads 0.0");
	check(read_at(base, 100.0f, 50.0f, &r) == 0 && r.temp == 100.0f,
	      "sensor: 100 C reads 100.0");

	// a threshold: the register gives back slightly less or more than 37.2,
	//  and the rounding must still land on it, so the device sees 37.2
	check(read_at(base, 37.2f, 50.0f, &r) == 0 && r.temp == HEATER_ON_BELOW,
	      "sensor: 37.2 C reads exactly the 37.2 threshold");
	check(r.humidity == RH_INCUBATE_LOW, "sensor: 50 %RH reads exactly the 50 threshold");
	check(read_at(base, 37.8f, 55.0f, &r) == 0 && r.temp == HEATER_OFF_AT,
	      "sensor: 37.8 C reads exactly the 37.8 threshold");
	check(r.time == 1000, "sensor: the reading gets the timestamp it was given");

	reading_t kept = {7, 7.0f, 7.0f};
	check(sensor_read(NULL, 0, &kept) == -1 && kept.time == 7,
	      "sensor: a NULL base fails and leaves *reading alone");
	check(sensor_read(base, 0, NULL) == -1, "sensor: a NULL reading fails");
}

// --- the clock ------------------------------------------------------------------

// formats t and compares it with want
static int time_is(time_t t, const char *want)
{
	char buf[32];
	return sensor_format_time(t, buf, sizeof buf) == 0 && strcmp(buf, want) == 0;
}

static void test_clock(void)
{
	time_t start = 1791273600;   // 2026-10-06 08:00:00 UTC

	check(time_is(start, "2026-10-06 08:00:00"), "clock: the start time prints as given");
	check(time_is(start + 59, "2026-10-06 08:00:59"), "clock: 59 seconds later");

	time_t before_midnight = 1791331199;   // 2026-10-06 23:59:59
	check(time_is(before_midnight, "2026-10-06 23:59:59"), "clock: 23:59:59");
	check(time_is(before_midnight + 1, "2026-10-07 00:00:00"),
	      "clock: one second after 23:59:59 is 00:00:00 the next day");

	time_t end_of_feb = 1803859199;   // 2027-02-28 23:59:59
	check(time_is(end_of_feb, "2027-02-28 23:59:59"), "clock: 28 February 2027");
	check(time_is(end_of_feb + 1, "2027-03-01 00:00:00"),
	      "clock: one second later is 1 March 2027");

	char buf[32] = "unchanged";
	check(sensor_format_time(start, buf, 19) == -1 && strcmp(buf, "unchanged") == 0,
	      "clock: a buffer one too small fails and is left alone");
	check(sensor_format_time(start, buf, 20) == 0, "clock: 20 characters is enough");
	check(sensor_format_time(start, NULL, 20) == -1, "clock: a NULL buffer fails");
}

int main(void)
{
	int rc = 0;
	uint32_t *base = iom361_initialize(3, 3, &rc);
	if (base == NULL || rc != 0) {
		printf("FAIL: iom361_initialize failed: %d\n", rc);
		return 1;
	}
	iom361_set_display(false);

	test_conversion(base);
	test_clock();
	return failures != 0;
}
