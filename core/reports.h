/*
 * reports.h
 * Declares the functions that count and add up the records.
 */
#ifndef REPORTS_H
#define REPORTS_H

#include "models.h"

int   countStatus(const Records *r, int status);
int   countOut(const Records *r, const char *hall);
float onTimeRate(const Records *r);
int   writeCsv(const Records *r, char *out, int size);

#endif
