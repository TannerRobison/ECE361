#include <math.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#include "iom361_r4.h"
#include "sensor.h"

// the AHT20 values are 20 bits wide, in bits 19..0 of their registers
#define SENSOR_MASK 0xFFFFFu

// 2^20, the full scale of a 20-bit value. A double, so dividing by it
//  never truncates like integer division would
#define SENSOR_FULL_SCALE 1048576.0

// rounds x to the nearest 0.1
static float round_tenth(double x)
{
	return (float)(round(x * 10.0) / 10.0);
}

int sensor_read(uint32_t *base, time_t now, reading_t *reading)
{
	if (base == NULL || reading == NULL) {
		return -1;
	}

	// read both registers before touching *reading, so a failed read
	//  leaves it unchanged
	int rc = 0;
	uint32_t raw_temp = iom361_readReg(base, TEMP_REG, &rc);
	if (rc != 0) {
		return -1;
	}
	uint32_t raw_humidity = iom361_readReg(base, HUMID_REG, &rc);
	if (rc != 0) {
		return -1;
	}

	raw_temp &= SENSOR_MASK;
	raw_humidity &= SENSOR_MASK;

	// the AHT20 datasheet formulas:
	//  temperature (C) = raw / 2^20 * 200 - 50
	//  humidity (%RH)  = raw / 2^20 * 100
	reading->temp = round_tenth(raw_temp / SENSOR_FULL_SCALE * 200.0 - 50.0);
	reading->humidity = round_tenth(raw_humidity / SENSOR_FULL_SCALE * 100.0);
	reading->time = now;

	return 0;
}

int sensor_format_time(time_t t, char *buf, size_t size)
{
	if (buf == NULL) {
		return -1;
	}

	// gmtime breaks t down in UTC; NULL if it can't
	struct tm *tm = gmtime(&t);
	if (tm == NULL) {
		return -1;
	}

	// format into a local buffer first, so buf is unchanged on failure.
	//  strftime returns 0 if the result doesn't fit
	char when[32];
	size_t n = strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", tm);
	if (n == 0 || n >= size) {
		return -1;
	}
	memcpy(buf, when, n + 1);
	return 0;
}
