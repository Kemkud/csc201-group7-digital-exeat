/*
 * journey.h
 * Declares how far a student is on a trip, and the road map with the time at every stop.
 */
#ifndef JOURNEY_H
#define JOURNEY_H

#include "models.h"
#include "roads.h"
#include "trail.h"

enum Stage { JN_PLANNED = 1, JN_GOING, JN_THERE, JN_BACK, JN_DONE };

typedef struct {
    int         stage;
    const Road *road;
    double      km;                 /* where the student is now, counted from the school    */
    double      away;               /* how far from the usual road, in km                   */
    time_t      seen;               /* when the last place came in, or 0                    */
    time_t      arrives;            /* when the student should reach the next end, or 0     */
    time_t      leaveBy;            /* the latest time to start the way back                */
    int         tooLate;            /* 1 if the student cannot be back in time any more     */
} Journey;

/* How a time in the road map is known: seen, worked out from places far apart, or still to come */
enum Known { KN_NOT, KN_PASSED, KN_ABOUT, KN_EXPECTED, KN_LATEST };

typedef struct {
    time_t there;                   /* when the student is at this stop on the way there */
    int    thereKnown;
    time_t back;                    /* the same on the way back */
    int    backKnown;
} StopTimes;

int    readJourney(const Exeat *e, const Trail *t, time_t now, Journey *j);
int    isGap(const Place *a, const Place *b);
void   readStopTimes(const Exeat *e, const Trail *t, const Journey *j, int stop, StopTimes *out);
time_t travelTime(double km);
double arrivedFrom(const Road *road);
void   describePlace(const Exeat *e, const Trail *t, const Journey *j, char *out, int size);
void   describeStage(const Exeat *e, const Journey *j, char *out, int size);

const char *stageName(int stage);
const char *knownName(int known);

#endif
