/*
 * approval.h
 * Declares the functions that staff use to decide on requests.
 */
#ifndef APPROVAL_H
#define APPROVAL_H

#include "models.h"

/* Three places must agree before a student leaves, in this order. */
enum Place { PL_HOSTEL, PL_AFFAIRS, PL_GATE, PLACES };

enum StepState { SP_LATER, SP_WAITS, SP_DONE, SP_SKIPPED };

/* What has happened at one of the three places */
typedef struct {
    int    state;             /* SP_LATER, SP_WAITS, ...                     */
    char   by[16];            /* staff ID of the person who agreed, or ""    */
    time_t when;              /* when that was, or 0                         */
} Step;

int         whoseTurn(const Records *r, const Exeat *e);
void        readSteps(const Records *r, const Exeat *e, Step steps[PLACES]);
const char *placeName(int place);

int canDecide(const Records *r, const Exeat *e, const Staff *who);
int canGiveTime(const Exeat *e, const Staff *who);
int countPending(const Records *r, const Staff *who);

int approveExeat(Records *r, int id, const Staff *who, time_t now);
int refuseExeat(Records *r, int id, const Staff *who, const char *why, time_t now);
int decideMoreTime(Records *r, int id, const Staff *who, int agreed, time_t now);

#endif
