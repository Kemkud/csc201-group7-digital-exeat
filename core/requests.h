/*
 * requests.h
 * Declares what a student can do: apply, cancel, and ask for more time.
 */
#ifndef REQUESTS_H
#define REQUESTS_H

#include "models.h"

int applyForExeat(Records *r, const Student *s, const Exeat *wanted, time_t now, int *id);
void tellAboutRequest(Records *r, const Student *s, const Exeat *e);
int cancelExeat(Records *r, const Student *s, int id, time_t now);
int askForMoreTime(Records *r, const Student *s, int id, time_t until, const char *why, time_t now);

#endif
