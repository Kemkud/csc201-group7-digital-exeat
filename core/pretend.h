/*
 * pretend.h
 * Declares the functions that play the phones of made-up students.
 */
#ifndef PRETEND_H
#define PRETEND_H

#include "journey.h"

time_t startsBack(const Journey *j);
void pretendTrip(Records *r, Exeat *e, time_t turnAt, time_t until);
void movePretendStudents(Records *r, time_t now);

#endif
