/*
 * status.h
 * Declares the checks that the program runs by itself.
 */
#ifndef STATUS_H
#define STATUS_H

#include "models.h"

int    updateStatuses(Records *r, time_t now);
time_t nextChange(const Records *r);

#endif
