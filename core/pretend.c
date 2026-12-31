/*
 * pretend.c
 * Plays the phones of the made-up students, so the map has people on it who really move.
 * They travel like a bus, stay in the town, and start the way back in good time.
 */
#include "pretend.h"
#include "tracking.h"

#define STEP_SECONDS 300            /* one place every five minutes          */
#define SPARE_TIME  1800            /* they want to be back half an hour early */

/* Returns when a made-up student begins the way back. */
time_t startsBack(const Journey *j)
{
    return j->leaveBy - SPARE_TIME;
}

/* Adds the place where a road has a certain km. */
static void putAt(Records *r, Exeat *e, Trail *t, double km, time_t when)
{
    Point p = pointAt(roadTo(e->town), km);

    notePlace(r, e, t, when, p.lat, p.lng, FROM_PHONE);
}

/*
 * Moves one student from the last place of the trail to where a bus would be by now.
 * turnAt: when the way back begins, or 0 to be back in time.
 */
void pretendTrip(Records *r, Exeat *e, time_t turnAt, time_t until)
{
    const double step = BUS_SPEED * STEP_SECONDS / 3600.0;      /* km */
    Trail   t;
    Journey j;
    time_t  when;
    double  km;
    int     back;

    loadTrail(e->id, &t);
    if (!readJourney(e, &t, until, &j) || t.count == 0)
    {
        return;
    }
    if (turnAt == 0)
    {
        turnAt = startsBack(&j);
    }
    when = j.seen;
    km = j.km;
    back = j.stage == JN_BACK || (j.stage == JN_THERE && when >= turnAt);
    if (when + STEP_SECONDS > until)
    {
        return;                                             /* nothing to do yet */
    }

    while (when + STEP_SECONDS <= until)
    {
        if (back && km <= 0)
        {
            when = until;                                   /* waits at the gate */
        }
        else if (!back && km >= j.road->km && when < turnAt)
        {
            when = turnAt < until ? turnAt : until;         /* stays in the town */
        }
        else
        {
            when += STEP_SECONDS;
            back = back || km >= j.road->km;
            km += back ? -step : step;
            km = km < 0 ? 0 : km > j.road->km ? j.road->km : km;
        }
        putAt(r, e, &t, km, when);
    }
    saveTrail(e->id, &t);
}

/* Moves every made-up student who is on a trip. */
void movePretendStudents(Records *r, time_t now)
{
    Exeat *e;
    int    i;

    for (i = 0; i < r->exeatCount; i++)
    {
        e = &r->exeats[i];
        if ((e->status == ST_OUT || e->status == ST_OVERDUE) && e->sharing == SH_PRETEND)
        {
            pretendTrip(r, e, 0, now);
        }
    }
}
