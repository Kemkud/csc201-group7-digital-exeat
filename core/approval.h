/*
 * approval.h
 * Declares the functions that staff use to decide on requests.
 */
#ifndef APPROVAL_H
#define APPROVAL_H

#include "models.h"

int decidesFor(const Records *r, const Exeat *e, const Staff *who);
int canDecide(const Records *r, const Exeat *e, const Staff *who);
int countPending(const Records *r, const Staff *who);

int approveExeat(Records *r, int id, const Staff *who, time_t now);
int refuseExeat(Records *r, int id, const Staff *who, const char *why);
int decideMoreTime(Records *r, int id, const Staff *who, int agreed, time_t now);

#endif
