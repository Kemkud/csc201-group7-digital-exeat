/*
 * requests.c
 * What a student can do: apply, cancel, and ask for more time.
 * Each function returns ALLOWED, or the reason why nothing was changed.
 */
#include <stdio.h>
#include <string.h>
#include "requests.h"
#include "answers.h"
#include "dates.h"
#include "notify.h"
#include "records.h"
#include "rules.h"
#include "storage.h"
#include "text.h"
#include "towns.h"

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

/* Counts the requests that a student has sent today. */
static int askedToday(const Records *r, const char *matric, time_t now)
{
    int total = 0;
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        total += strcmp(r->exeats[i].matric, matric) == 0 && sameDay(r->exeats[i].sentAt, now);
    }
    return total;
}

/* Tells the guardian that the student has asked for an exeat. */
void tellAboutRequest(Records *r, const Student *s, const Exeat *e)
{
    char message[MESSAGE_SIZE];
    char leave[20], back[20];

    formatDateTime(e->leaveAt, leave, sizeof leave);
    formatDateTime(e->returnBy, back, sizeof back);
    sprintf(message, "%s has asked for an exeat: %s, to %s. Leaves %s, back by %s. "
                     "It is not approved yet.",
            s->name, typeName(e->type), e->destination, leave, back);
    sendNotice(r, s, message, e->sentAt);
}

/*
 * Sends a request to the hostel, and tells the guardian about it at once.
 * Nothing is saved unless every rule is met. It puts the number of the new request in *id.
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
    if (findTown(wanted->town) == NULL)
    {
        return NO_TOWN;
    }
    answer = checkEligibility(r, s, wanted, now);
    if (answer != ALLOWED)
    {
        return answer;
    }
    if (askedToday(r, s->matric, now) >= ASK_PER_DAY)
    {
        return ASKED_TOO_OFTEN;             /* nobody should flood a guardian with messages */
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
    strcpy(e->town, findTown(wanted->town)->name);
    r->exeatCount++;
    if (!saveExeats(r))
    {
        return NOT_SAVED;
    }
    tellAboutRequest(r, s, e);
    return ALLOWED;
}

/* Cancels a request, or a pass that has not been used. The guardian knows about it, so tell them. */
int cancelExeat(Records *r, const Student *s, int id, time_t now)
{
    Exeat *e = findOwnExeat(r, s, id);
    char   message[MESSAGE_SIZE];

    if (e == NULL || (e->status != ST_PENDING && e->status != ST_APPROVED))
    {
        return NOTHING_TO_CANCEL;
    }

    e->status = ST_CANCELLED;
    if (!saveExeats(r))
    {
        return NOT_SAVED;
    }
    sprintf(message, "%s has cancelled the exeat to %s.", s->name, e->destination);
    sendNotice(r, s, message, now);
    return ALLOWED;
}

/* Asks for a later return time while the student is out. Student Affairs answers. */
int askForMoreTime(Records *r, const Student *s, int id, time_t until, const char *why, time_t now)
{
    Exeat *e = findOwnExeat(r, s, id);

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
