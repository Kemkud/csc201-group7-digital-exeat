/*
 * requests.c
 * What a student can do: apply, cancel, and ask for more time.
 * Each function returns ALLOWED, or the reason why nothing was changed.
 */
#include <stdio.h>
#include <string.h>
#include "requests.h"
#include "answers.h"
#include "notify.h"
#include "records.h"
#include "rules.h"
#include "storage.h"
#include "text.h"

/* Returns the next free request number. */
static int nextId(const Records *r)
{
    int highest = 0;
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        if (r->exeats[i].id > highest)
        {
            highest = r->exeats[i].id;
        }
    }
    return highest + 1;
}

/* Finds one of the student's own exeats. Returns NULL if it belongs to somebody else. */
static Exeat *myExeat(Records *r, const Student *s, int id)
{
    int i = findExeat(r, id);

    if (i == -1 || strcmp(r->exeats[i].matric, s->matric) != 0)
    {
        return NULL;
    }
    return &r->exeats[i];
}

/*
 * Sends a request. Nothing is saved unless every rule is met.
 * It puts the number of the new request in *id.
 */
int applyForExeat(Records *r, const Student *s, const Exeat *wanted, time_t now, int *id)
{
    Exeat *e;
    int    answer;

    if (wanted->destination[0] == '\0' || wanted->reason[0] == '\0' ||
        wanted->type < DAY || wanted->type > EMERGENCY)
    {
        return MISSING;
    }
    answer = checkEligibility(r, s, wanted, now);
    if (answer != ALLOWED)
    {
        return answer;
    }
    if (r->exeatCount == MAX_EXEATS)
    {
        return LIST_FULL;
    }

    *id = nextId(r);
    e = &r->exeats[r->exeatCount];
    memset(e, 0, sizeof *e);            /* no PIN, no exit time, no notes yet */
    e->id = *id;
    e->type = wanted->type;
    e->sentAt = now;
    e->leaveAt = wanted->leaveAt;
    e->returnBy = wanted->returnBy;
    e->status = ST_PENDING;
    strcpy(e->matric, s->matric);
    strcpy(e->destination, wanted->destination);
    strcpy(e->reason, wanted->reason);
    r->exeatCount++;
    return saveExeats(r) ? ALLOWED : NOT_SAVED;
}

/* Cancels a request, or a pass that has not been used. */
int cancelExeat(Records *r, const Student *s, int id, time_t now)
{
    Exeat *e = myExeat(r, s, id);
    char   message[MESSAGE_SIZE];
    int    wasApproved;

    if (e == NULL || (e->status != ST_PENDING && e->status != ST_APPROVED))
    {
        return NOTHING_TO_CANCEL;
    }

    wasApproved = e->status == ST_APPROVED;
    e->status = ST_CANCELLED;
    if (!saveExeats(r))
    {
        return NOT_SAVED;
    }
    if (wasApproved)
    {
        /* The guardian was told about this trip, so tell them it is off. */
        sprintf(message, "%s has cancelled the exeat to %s.", s->name, e->destination);
        sendNotice(r, s, message, now);
    }
    return ALLOWED;
}

/* Asks for a later return time while the student is out. Staff decide on it. */
int askForMoreTime(Records *r, const Student *s, int id, time_t until, const char *why, time_t now)
{
    Exeat *e = myExeat(r, s, id);

    if (e == NULL || (e->status != ST_OUT && e->status != ST_OVERDUE))
    {
        return NOT_OUT;
    }
    if (why[0] == '\0')
    {
        return MISSING;
    }
    if (until <= e->returnBy || until <= now)
    {
        return NOT_LATER;
    }
    e->moreTime = until;
    copyText(e->moreWhy, sizeof e->moreWhy, why);
    return saveExeats(r) ? ALLOWED : NOT_SAVED;
}
