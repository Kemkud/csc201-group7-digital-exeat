/*
 * gate.c
 * The main gate: makes the PIN, checks passes, and records every exit and return.
 * The gate agrees last, after the hostel and Student Affairs. One PIN covers one
 * trip: out once, back once.
 */
#include <stdio.h>
#include <string.h>
#include "gate.h"
#include "answers.h"
#include "dates.h"
#include "notify.h"
#include "platform.h"
#include "records.h"
#include "rules.h"
#include "storage.h"
#include "tracking.h"

/* Makes a new 6-digit PIN that no other usable pass has. */
void makePin(const Records *r, char pin[7])
{
    unsigned char random;
    int i;

    do
    {
        i = 0;
        while (i < 6)
        {
            randomBytes(&random, 1);
            if (random < 250)               /* 250 to 255 would make 0 to 5 more likely */
            {
                pin[i] = (char)('0' + random % 10);
                i++;
            }
        }
        pin[6] = '\0';
    } while (findByPin(r, pin) != -1);
}

/* Returns the position of the usable pass with this PIN, or -1 if there is none. */
int findByPin(const Records *r, const char *pin)
{
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        if (isUsable(&r->exeats[i]) && strcmp(r->exeats[i].pin, pin) == 0)
        {
            return i;
        }
    }
    return -1;
}

/* Returns the position of a student's usable pass, or -1 if there is none. */
int findByMatric(const Records *r, const char *matric)
{
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        if (isUsable(&r->exeats[i]) && strcmp(r->exeats[i].matric, matric) == 0)
        {
            return i;
        }
    }
    return -1;
}

/* Tells security why a student has no pass: it is not approved yet, or there is none. */
int whyNoPass(const Records *r, const char *matric)
{
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        if (r->exeats[i].status == ST_PENDING && strcmp(r->exeats[i].matric, matric) == 0)
        {
            return NOT_APPROVED;
        }
    }
    return NOT_USABLE;
}

/* Checks if a pass can be used at the gate now. Returns ALLOWED, or the reason why not. */
int checkPass(const Exeat *e, time_t now)
{
    if (!isUsable(e))
    {
        return NOT_USABLE;
    }
    if (e->status == ST_APPROVED && !sameDay(now, e->leaveAt))
    {
        return NOT_TODAY;
    }
    return ALLOWED;
}

/*
 * The last approval: lets a student out, begins the trail and tells the guardian.
 * Returns ALLOWED, or the reason why the student may not leave.
 */
int letOut(Records *r, int id, const Staff *who, time_t now)
{
    const Student *s;
    Exeat *e;
    char   message[MESSAGE_SIZE];
    char   when[20], back[20];
    int    i = findExeat(r, id);

    if (i == -1 || r->exeats[i].status != ST_APPROVED)
    {
        return NOT_USABLE;
    }
    e = &r->exeats[i];
    if (checkPass(e, now) != ALLOWED)
    {
        return checkPass(e, now);
    }

    e->status = ST_OUT;
    e->exitTime = now;
    strcpy(e->letOutBy, who->id);
    startTracking(e, now);
    if (!saveExeats(r))
    {
        return NOT_SAVED;
    }

    s = &r->students[findStudent(r, e->matric)];
    formatDateTime(now, when, sizeof when);
    formatDateTime(e->returnBy, back, sizeof back);
    sprintf(message, "%s left campus at %s and is due back by %s.", s->name, when, back);
    addFollowLink(message, sizeof message, e->key);
    sendNotice(r, s, message, now);
    return ALLOWED;
}

/*
 * Lets a student in: records the time and tells the guardian. The PIN stops
 * working. A late student goes on hold until Student Affairs clears it.
 */
int letIn(Records *r, int id, const Staff *who, time_t now)
{
    Student *s;
    Exeat   *e;
    char     message[MESSAGE_SIZE];
    char     when[20];
    int      i = findExeat(r, id);

    if (i == -1 || (r->exeats[i].status != ST_OUT && r->exeats[i].status != ST_OVERDUE))
    {
        return NOT_USABLE;
    }

    e = &r->exeats[i];
    s = &r->students[findStudent(r, e->matric)];
    e->returnTime = now;
    e->status = now > e->returnBy ? ST_RETURNED_LATE : ST_RETURNED;
    e->moreTime = 0;                        /* no longer needs more time */
    e->moreWhy[0] = '\0';
    strcpy(e->letInBy, who->id);
    endTracking(e, now);
    if (e->status == ST_RETURNED_LATE)
    {
        s->disciplinaryHold = 1;
    }
    if (!saveExeats(r) || !saveStudents(r))
    {
        return NOT_SAVED;
    }

    formatDateTime(now, when, sizeof when);
    sprintf(message, "%s returned to campus at %s.", s->name, when);
    sendNotice(r, s, message, now);
    return ALLOWED;
}
