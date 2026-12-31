/*
 * status.c
 * The checks that the program runs by itself. Nobody has to press a button for a
 * student to become overdue, or for an old pass to stop working.
 */
#include <stdio.h>
#include <string.h>
#include "status.h"
#include "dates.h"
#include "notify.h"
#include "records.h"
#include "storage.h"
#include "tracking.h"

#define ONE_DAY 86400

/* Returns the moment when an exeat will change by itself, or 0 if it never will. */
static time_t changesAt(const Exeat *e)
{
    time_t tooLate = e->returnBy + 60;              /* the first minute after the return time */
    time_t midnight = startOfDay(e->leaveAt) + ONE_DAY;

    if (e->status == ST_OUT)
    {
        return tooLate;
    }
    if (e->status == ST_PENDING || e->status == ST_APPROVED)
    {
        return tooLate < midnight ? tooLate : midnight;
    }
    if (e->returnTime != 0 && e->key[0] != '\0')
    {
        return e->returnTime + KEEP_DAYS * ONE_DAY;     /* its places are deleted then */
    }
    return 0;
}

/*
 * Goes through every exeat and changes the ones whose time has come:
 *   a student who is out past the return time becomes overdue,
 *   a request or pass that was not used on its leaving date expires,
 *   and a week after the return, the places where the student has been are deleted.
 * Returns how many exeats were changed.
 */
int updateStatuses(Records *r, time_t now)
{
    const Student *s;
    Exeat *e;
    char   message[MESSAGE_SIZE];
    char   back[20];
    int    changed = 0;
    int    i;

    for (i = 0; i < r->exeatCount; i++)
    {
        e = &r->exeats[i];
        if (changesAt(e) == 0 || now < changesAt(e))
        {
            continue;
        }

        changed++;
        if (e->returnTime != 0)
        {
            forgetPlaces(e);
            continue;
        }
        s = &r->students[findStudent(r, e->matric)];
        message[0] = '\0';
        if (e->status == ST_OUT)
        {
            e->status = ST_OVERDUE;
            formatDateTime(e->returnBy, back, sizeof back);
            sprintf(message, "%s has not returned to campus. The return time was %s.", s->name, back);
        }
        else
        {
            if (e->status == ST_APPROVED)
            {
                sprintf(message, "%s did not use the exeat to %s. It has expired.",
                        s->name, e->destination);
            }
            e->status = ST_EXPIRED;
        }
        if (message[0] != '\0')
        {
            sendNotice(r, s, message, now);
        }
    }

    if (changed > 0)
    {
        saveExeats(r);
    }
    return changed;
}

/* Returns the next moment when updateStatuses() will have work to do, or 0 for never. */
time_t nextChange(const Records *r)
{
    time_t soonest = 0;
    time_t when;
    int    i;

    for (i = 0; i < r->exeatCount; i++)
    {
        when = changesAt(&r->exeats[i]);
        if (when != 0 && (soonest == 0 || when < soonest))
        {
            soonest = when;
        }
    }
    return soonest;
}
