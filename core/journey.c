/*
 * journey.c
 * Turns the trail of a student into answers: how far, which way, when to expect the
 * student, and the time at every stop of the road map.
 *
 * Every expected time comes from one simple rule: a bus makes BUS_SPEED km in an hour.
 */
#include <stdio.h>
#include <string.h>
#include "journey.h"

#define TURNED_KM 5                 /* this far back along the road means the student has turned round */
#define NEAR_KM   3                 /* closer than this to a stop is "near" it */
#define LONG_GAP  (20 * 60)         /* seconds without a place: a time in between is a guess */

/* Returns how many seconds a bus needs for a number of km, in whole minutes. */
time_t travelTime(double km)
{
    return (time_t)(km / BUS_SPEED * 60 + 0.5) * 60;
}

/*
 * Returns the km where a student counts as arrived. A town begins before its middle:
 * in the last tenth of the road, but at least 2 km and at most ARRIVED_KM before it.
 */
double arrivedFrom(const Road *road)
{
    double before = road->km / 10;

    before = before < 2 ? 2 : before > ARRIVED_KM ? ARRIVED_KM : before;
    return road->km - before;
}

/* Returns the furthest point that a trail has reached, in km from the school. */
static double furthest(const Trail *t)
{
    double most = 0;
    int    i;

    for (i = 0; i < t->count; i++)
    {
        if (t->places[i].km > most)
        {
            most = t->places[i].km;
        }
    }
    return most;
}

/* Works out which part of the trip this is. */
static int findStage(const Exeat *e, const Trail *t, const Journey *j)
{
    if (e->returnTime != 0)
    {
        return JN_DONE;
    }
    if (e->exitTime == 0)
    {
        return JN_PLANNED;
    }
    if (e->arrivedAt != 0)
    {
        return j->km < arrivedFrom(j->road) ? JN_BACK : JN_THERE;
    }
    return j->km < furthest(t) - TURNED_KM ? JN_BACK : JN_GOING;
}

/*
 * Works out where a student is on the road.
 * Returns 1, or 0 if the exeat has no town from the table, so there is no road.
 */
int readJourney(const Exeat *e, const Trail *t, time_t now, Journey *j)
{
    memset(j, 0, sizeof *j);
    j->road = roadTo(e->town);
    if (j->road == NULL)
    {
        return 0;
    }
    if (t->count > 0)
    {
        j->km = t->places[t->count - 1].km;
        j->away = t->places[t->count - 1].away;
        j->seen = t->places[t->count - 1].when;
    }
    j->stage = findStage(e, t, j);
    j->leaveBy = e->returnBy - travelTime(j->road->km);

    if (j->stage == JN_GOING)
    {
        j->arrives = j->seen + travelTime(j->road->km - j->km);
        j->tooLate = now + travelTime(j->km) > e->returnBy;
    }
    else if (j->stage == JN_THERE)
    {
        j->tooLate = now + travelTime(j->km) > e->returnBy;
    }
    else if (j->stage == JN_BACK)
    {
        j->arrives = j->seen + travelTime(j->km);
        j->tooLate = j->arrives > e->returnBy || now > e->returnBy;
    }
    return 1;
}

/* Returns 1 if so much time lies between two places that nobody knows what happened in it. */
int isGap(const Place *a, const Place *b)
{
    return b->when - a->when > LONG_GAP;
}

/*
 * Works out when the student passed a certain km between two places on the trail.
 * Returns how well that is known.
 */
static int timeBetween(const Place *a, const Place *b, double km, time_t *when)
{
    double part = a->km == b->km ? 1 : (km - a->km) / (b->km - a->km);

    *when = a->when + (time_t)(part * (double)(b->when - a->when));
    return isGap(a, b) ? KN_ABOUT : KN_PASSED;
}

/* Finds out when a student first came past a certain km on the way there. */
static int passedThere(const Trail *t, double km, time_t *when)
{
    int i;

    for (i = 1; i < t->count; i++)
    {
        if (t->places[i].km >= km)
        {
            return timeBetween(&t->places[i - 1], &t->places[i], km, when);
        }
    }
    return KN_NOT;
}

/* Finds out when a student last came past a certain km on the way back. */
static int passedBack(const Trail *t, double km, time_t *when)
{
    int i;

    for (i = t->count - 2; i >= 0; i--)
    {
        if (t->places[i].km > km)
        {
            return timeBetween(&t->places[i], &t->places[i + 1], km, when);
        }
    }
    return KN_NOT;
}

/* Fills in when the student is at a stop on the way there. */
static void timeThere(const Exeat *e, const Trail *t, const Journey *j, int stop, StopTimes *out)
{
    double km = j->road->stops[stop].km;

    if (j->stage == JN_PLANNED)
    {
        out->there = e->leaveAt + travelTime(km);
        out->thereKnown = KN_EXPECTED;
    }
    else if (stop == 0)
    {
        out->there = e->exitTime;
        out->thereKnown = KN_PASSED;
    }
    else if (stop == j->road->stopCount - 1 && e->arrivedAt != 0)
    {
        out->there = e->arrivedAt;
        out->thereKnown = KN_PASSED;
    }
    else
    {
        out->thereKnown = passedThere(t, km, &out->there);
    }
    if (out->thereKnown == KN_NOT && j->stage == JN_GOING)
    {
        out->there = j->seen + travelTime(km - j->km);
        out->thereKnown = KN_EXPECTED;
    }
}

/* Fills in when the student is at a stop on the way back. */
static void timeBack(const Exeat *e, const Trail *t, const Journey *j, int stop, StopTimes *out)
{
    double km = j->road->stops[stop].km;

    if (j->stage != JN_BACK && j->stage != JN_DONE)
    {
        out->back = e->returnBy - travelTime(km);       /* later than this is too late */
        out->backKnown = KN_LATEST;
    }
    else if (stop == 0 && j->stage == JN_DONE)
    {
        out->back = e->returnTime;
        out->backKnown = KN_PASSED;
    }
    else if (km <= j->km)
    {
        out->back = j->seen + travelTime(j->km - km);
        out->backKnown = KN_EXPECTED;
    }
    else
    {
        km = stop == j->road->stopCount - 1 ? arrivedFrom(j->road) : km;
        out->backKnown = passedBack(t, km, &out->back);
    }
}

/* Works out both times for one stop of the road map. Stop 0 is the school. */
void readStopTimes(const Exeat *e, const Trail *t, const Journey *j, int stop, StopTimes *out)
{
    memset(out, 0, sizeof *out);
    timeThere(e, t, j, stop, out);
    timeBack(e, t, j, stop, out);
}

/* Says in words where a student was seen last, such as "between Ikirun and Offa". */
void describePlace(const Exeat *e, const Trail *t, const Journey *j, char *out, int size)
{
    const Place *last;
    const Stop  *stops = j->road->stops;
    int i = 0;

    if (t->count == 0)
    {
        snprintf(out, (size_t)size, "at school");
        return;
    }
    if (j->away > OFF_ROAD_KM)
    {
        last = &t->places[t->count - 1];
        snprintf(out, (size_t)size, "near %s, %.0f km from the usual road",
                 nearestTown(last->lat, last->lng)->name, j->away);
        return;
    }
    if (j->stage == JN_THERE)
    {
        snprintf(out, (size_t)size, "in %s", e->town);
        return;
    }
    while (i < j->road->stopCount - 2 && stops[i + 1].km <= j->km)
    {
        i++;
    }
    if (j->km - stops[i].km < NEAR_KM || stops[i + 1].km - j->km < NEAR_KM)
    {
        i += stops[i + 1].km - j->km < j->km - stops[i].km;
        snprintf(out, (size_t)size, "near %s", stops[i].name);
        return;
    }
    snprintf(out, (size_t)size, "between %s and %s", stops[i].name, stops[i + 1].name);
}

/* Says in words which part of the trip this is. */
void describeStage(const Exeat *e, const Journey *j, char *out, int size)
{
    switch (j->stage)
    {
        case JN_GOING: snprintf(out, (size_t)size, "On the way to %s", e->town); break;
        case JN_THERE: snprintf(out, (size_t)size, "In %s", e->town);            break;
        case JN_BACK:  snprintf(out, (size_t)size, "On the way back");           break;
        case JN_DONE:  snprintf(out, (size_t)size, "Back at school");            break;
        default:       snprintf(out, (size_t)size, "Not left yet");              break;
    }
}

const char *stageName(int stage)
{
    static const char *names[] = { "?", "Planned", "Going", "There", "Back", "Done" };

    return names[stage >= JN_PLANNED && stage <= JN_DONE ? stage : 0];
}

const char *knownName(int known)
{
    static const char *names[] = { "", "passed", "about", "expected", "latest" };

    return names[known >= KN_NOT && known <= KN_LATEST ? known : 0];
}
