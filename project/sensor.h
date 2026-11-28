#ifndef SENSOR_H
#define SENSOR_H

#include <stddef.h>
#include <stdint.h>
#include <time.h>

// one reading from the AHT20 temperature/humidity sensor
typedef struct {
	time_t time;     // when it was taken
	float temp;      // degrees Celsius, rounded to 0.1
	float humidity;  // %RH, rounded to 0.1
} reading_t;

// takes the iom361 base address, the current time, and where to put the result.
//  reads the temperature and humidity registers, converts them to Celsius
//  and %RH rounded to 0.1, and puts them in *reading with the timestamp now.
//  returns 0, or -1 if base or reading is NULL or a register read fails:
//  then *reading is unchanged.
//  assumes base came from iom361_initialize
int sensor_read(uint32_t *base, time_t now, reading_t *reading);

// takes a time and a buffer with room for size characters.
//  writes t in UTC as "2026-10-06 08:00:46" (20 characters including the
//  '\0'). UTC, so the result is the same on every computer.
//  returns 0, or -1 if buf is NULL, too small, or t can't be broken down:
//  then buf is unchanged
int sensor_format_time(time_t t, char *buf, size_t size);

#endif
