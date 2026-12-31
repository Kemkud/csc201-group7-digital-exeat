/*
 * rules.c
 * Every rule about who may leave and when. A rule is only ever written once.
 * The numbers in the rules are in models.h.
 */
#include <string.h>
#include "rules.h"
#include "answers.h"
#include "dates.h"
#include "journey.h"

/* Returns 1 if the PIN of this exeat still works at the gate. */
int isUsable(const Exeat *e)
{
    return e->status == ST_APPROVED || e->status == ST_OUT || e->status == ST_OVERDUE;
}

/* Returns 1 if a student already has an exeat that is not finished. */
int hasOpenExeat(const Records *r, const char *matric)
{
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        if (strcmp(r->exeats[i].matric, matric) == 0 &&
            (r->exeats[i].status == ST_PENDING || isUsable(&r->exeats[i])))
        {
            return 1;
        }
    }
    return 0;
}

/* Counts a student's home exeats in the month that contains the given time. */
int countHomeTrips(const Records *r, const char *matric, time_t month)
{
    const Exeat *e;
    int total = 0;
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        e = &r->exeats[i];
        if (strcmp(e->matric, matric) != 0 || e->type != HOME)
        {
            continue;
        }
        if (e->status == ST_REFUSED || e->status == ST_CANCELLED || e->status == ST_EXPIRED)
        {
            continue;                       /* the student never travelled */
        }
        if (sameMonth(e->leaveAt, month))
        {
            total++;
        }
    }
    return total;
}

/* Returns 1 if any part of a trip falls in a closed period, such as exam weeks. */
int isClosed(const Records *r, time_t from, time_t to)
{
    int i;

    for (i = 0; i < r->closedCount; i++)
    {
        if (from <= r->closed[i].to && to >= r->closed[i].from)
        {
            return 1;
        }
    }
    return 0;
}

/*
 * Checks if a student may apply at all, before any dates are typed.
 * Returns ALLOWED, or the reason why not.
 */
int checkStanding(const Records *r, const Student *s, int type)
{
    if (hasOpenExeat(r, s->matric))
    {
        return OPEN_EXEAT;
    }
    if (type == EMERGENCY)
    {
        return ALLOWED;                     /* an emergency skips the holds */
    }
    if (s->academicHold)
    {
        return ACADEMIC_HOLD;
    }
    if (s->disciplinaryHold)
    {
        return DISCIPLINARY_HOLD;
    }
    return ALLOWED;
}

/*
 * Checks a complete request against every rule.
 * Returns ALLOWED, or the reason why it cannot be sent.
 */
int checkEligibility(const Records *r, const Student *s, const Exeat *wanted, time_t now)
{
    int standing = checkStanding(r, s, wanted->type);
    const Road *road;

    if (standing != ALLOWED)
    {
        return standing;
    }
    if (wanted->leaveAt < now && !sameDay(wanted->leaveAt, now))
    {
        return DATE_PASSED;
    }
    if (wanted->returnBy <= wanted->leaveAt || wanted->returnBy <= now)
    {
        return RETURN_FIRST;
    }
    if (wanted->type == DAY && !sameDay(wanted->leaveAt, wanted->returnBy))
    {
        return NOT_SAME_DAY;
    }
    if (wanted->type == HOME)
    {
        if (sameDay(wanted->leaveAt, wanted->returnBy))
        {
            return NOT_OVERNIGHT;
        }
        if (difftime(wanted->leaveAt, now) / 3600.0 < NOTICE_HOURS)
        {
            return SHORT_NOTICE;
        }
        if (isClosed(r, wanted->leaveAt, wanted->returnBy))
        {
            return CLOSED_PERIOD;
        }
        if (countHomeTrips(r, s->matric, wanted->leaveAt) >= HOME_PER_MONTH)
        {
            return HOME_LIMIT;
        }
    }
    road = roadTo(wanted->town);
    if (wanted->type != EMERGENCY && road != NULL &&
        wanted->returnBy - wanted->leaveAt < 2 * travelTime(road->km))
    {
        return TOO_FAR;
    }
    return ALLOWED;
}

/* Returns how many hours late a student is or was. 0 means on time. */
double hoursLate(const Exeat *e, time_t now)
{
    time_t end = now;

    if (e->returnTime != 0)
    {
        end = e->returnTime;                /* already back, so stop counting */
    }
    if (end <= e->returnBy)
    {
        return 0.0;
    }
    return difftime(end, e->returnBy) / 3600.0;
}
