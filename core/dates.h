/*
 * dates.h
 * Declares the functions that work with dates and times.
 */
#ifndef DATES_H
#define DATES_H

#include <time.h>

time_t timeNow(void);
void   setClockAhead(long seconds);
void   schoolTime(time_t t, struct tm *out);
int    parseDateTime(const char *text, time_t *out);
void   formatDateTime(time_t t, char *out, int size);
void   formatHours(double hours, char *out, int size);
int    sameDay(time_t a, time_t b);
int    sameMonth(time_t a, time_t b);
time_t startOfDay(time_t t);

#endif
