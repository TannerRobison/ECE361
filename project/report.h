#ifndef REPORT_H
#define REPORT_H

#include <stddef.h>
#include <stdio.h>
#include <time.h>

#include "store.h"

// the band, inclusive: a reading of exactly 37.0 or 38.0 C is inside it
#define REPORT_LOW  37.0f
#define REPORT_HIGH 38.0f

// the result of the report: the readings outside the band
typedef struct {
	size_t count;   // how many readings were outside the band
	time_t first;   // the earliest of them; only meaningful if count > 0
	time_t last;    // the latest of them; only meaningful if count > 0
} report_t;

// takes a store and where to put the result.
//  walks every record in the store and counts the ones whose temperature is
//  below REPORT_LOW or above REPORT_HIGH, keeping the earliest and latest
//  timestamp among them. The store is in humidity order, not time order, so
//  first and last are the smallest and largest timestamp, not the first and
//  last record visited.
//  returns 0, or -1 if store or out is NULL: then *out is unchanged.
//  assumes store is NULL or a live store
int  report_compute(const store_t *store, report_t *out);

// takes a stream, a result and the start time of the run.
//  prints one line to f, with first and last as ticks (seconds since start):
//      report: count=5 first=120 last=900
//      report: count=0 (condition never held)
//  does nothing if f or r is NULL.
void report_print(FILE *f, const report_t *r, time_t start);

#endif
