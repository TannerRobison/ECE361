#include "report.h"

// callback for store_walk: adds the record to the report in context if its
//  temperature is outside the band
static void count_if_outside(const record_t *record, void *context)
{
	report_t *report = context;
	float temp = record->reading.temp;
	time_t t = record->reading.time;

	// the band is inclusive, so 37.0 and 38.0 are inside
	if (temp >= REPORT_LOW && temp <= REPORT_HIGH) {
		return;
	}

	// the walk is in humidity order, so keep the smallest and largest time
	//  seen, not the first and last record visited
	if (report->count == 0 || t < report->first) {
		report->first = t;
	}
	if (report->count == 0 || t > report->last) {
		report->last = t;
	}
	report->count++;
}

int report_compute(const store_t *store, report_t *out)
{
	if (store == NULL || out == NULL) {
		return -1;
	}

	// fill a local copy, so *out is only written once the walk is done
	report_t report = {0, 0, 0};
	store_walk(store, count_if_outside, &report);
	*out = report;
	return 0;
}

void report_print(FILE *f, const report_t *r, time_t start)
{
	if (f == NULL || r == NULL) {
		return;
	}

	if (r->count == 0) {
		fprintf(f, "report: count=0 (condition never held)\n");
		return;
	}

	// a tick is seconds since the start of the run
	fprintf(f, "report: count=%zu first=%lld last=%lld\n", r->count,
		(long long)(r->first - start), (long long)(r->last - start));
}
