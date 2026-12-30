/*
 * rules.h
 * Declares every rule of the exeat system.
 */
#ifndef RULES_H
#define RULES_H

#include "models.h"

int    checkStanding(const Records *r, const Student *s, int type);
int    checkEligibility(const Records *r, const Student *s, const Exeat *wanted, time_t now);
int    hasOpenExeat(const Records *r, const char *matric);
int    countHomeTrips(const Records *r, const char *matric, time_t month);
int    isClosed(const Records *r, time_t from, time_t to);
int    isUsable(const Exeat *e);
double hoursLate(const Exeat *e, time_t now);

#endif
