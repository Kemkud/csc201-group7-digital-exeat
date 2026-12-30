/*
 * approval.c
 * Where staff decide on requests. Hall wardens decide on day exeats from their own
 * hall. Student Affairs decides on home and emergency exeats, and on day exeats
 * from a hall that has no warden.
 */
#include <stdio.h>
#include <string.h>
#include "approval.h"
#include "answers.h"
#include "dates.h"
#include "gate.h"
#include "notify.h"
#include "records.h"
#include "storage.h"
#include "text.h"

/* Returns 1 if this staff member is the one who decides on this exeat, or 0 if not. */
int decidesFor(const Records *r, const Exeat *e, const Staff *who)
{
    int i = findStudent(r, e->matric);

    if (i == -1)
    {
        return 0;
    }
    if (who->role == ROLE_WARDEN)
    {
        return e->type == DAY && strcmp(r->students[i].hall, who->hall) == 0;
    }
    if (who->role == ROLE_AFFAIRS)
    {
        return e->type != DAY || !hallHasWarden(r, r->students[i].hall);
    }
    return 0;
}

/* Returns 1 if this staff member may approve or refuse this request now. */
int canDecide(const Records *r, const Exeat *e, const Staff *who)
{
    return e->status == ST_PENDING && decidesFor(r, e, who);
}

/* Returns how many decisions are waiting for this staff member. */
int countPending(const Records *r, const Staff *who)
{
    int total = 0;
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        if (canDecide(r, &r->exeats[i], who) ||
            (r->exeats[i].moreTime != 0 && decidesFor(r, &r->exeats[i], who)))
        {
            total++;
        }
    }
    return total;
}

/*
 * Approves a request: creates the PIN and tells the guardian the dates.
 * Returns ALLOWED, or NOT_YOURS if this person may not decide on it.
 */
int approveExeat(Records *r, int id, const Staff *who, time_t now)
{
    const Student *s;
    Exeat *e;
    char   message[MESSAGE_SIZE];
    char   leave[20], back[20];
    int    i = findExeat(r, id);

    if (i == -1 || !canDecide(r, &r->exeats[i], who))
    {
        return NOT_YOURS;
    }

    e = &r->exeats[i];
    makePin(r, e->pin);
    e->status = ST_APPROVED;
    strcpy(e->decidedBy, who->id);
    if (!saveExeats(r))
    {
        return NOT_SAVED;
    }

    s = &r->students[findStudent(r, e->matric)];
    formatDateTime(e->leaveAt, leave, sizeof leave);
    formatDateTime(e->returnBy, back, sizeof back);
    sprintf(message, "Exeat approved for %s: %s, to %s. Leaves %s, back by %s.",
            s->name, typeName(e->type), e->destination, leave, back);
    sendNotice(r, s, message, now);
    return ALLOWED;
}

/* Refuses a request and keeps the reason for the student. */
int refuseExeat(Records *r, int id, const Staff *who, const char *why)
{
    int i = findExeat(r, id);

    if (i == -1 || !canDecide(r, &r->exeats[i], who))
    {
        return NOT_YOURS;
    }
    if (why[0] == '\0')
    {
        return WHY_MISSING;
    }
    r->exeats[i].status = ST_REFUSED;
    strcpy(r->exeats[i].decidedBy, who->id);
    copyText(r->exeats[i].note, sizeof r->exeats[i].note, why);
    return saveExeats(r) ? ALLOWED : NOT_SAVED;
}

/*
 * Answers a student who asked for more time.
 * agreed: 1 moves the return time and tells the guardian, 0 leaves it as it was.
 */
int decideMoreTime(Records *r, int id, const Staff *who, int agreed, time_t now)
{
    const Student *s;
    Exeat *e;
    char   message[MESSAGE_SIZE];
    char   back[20];
    int    i = findExeat(r, id);

    if (i == -1 || r->exeats[i].moreTime == 0 || !decidesFor(r, &r->exeats[i], who))
    {
        return NOT_YOURS;
    }

    e = &r->exeats[i];
    if (agreed)
    {
        e->returnBy = e->moreTime;
        e->note[0] = '\0';
        if (e->returnBy >= now)
        {
            e->status = ST_OUT;         /* no longer overdue */
        }
    }
    else
    {
        strcpy(e->note, "More time was refused.");
    }
    e->moreTime = 0;
    e->moreWhy[0] = '\0';
    if (!saveExeats(r))
    {
        return NOT_SAVED;
    }

    if (agreed)
    {
        s = &r->students[findStudent(r, e->matric)];
        formatDateTime(e->returnBy, back, sizeof back);
        sprintf(message, "%s now has until %s to return to campus.", s->name, back);
        sendNotice(r, s, message, now);
    }
    return ALLOWED;
}
