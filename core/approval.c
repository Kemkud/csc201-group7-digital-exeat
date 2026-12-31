/*
 * approval.c
 * Where staff decide on requests. Every request goes to three places, one after the
 * other. The hall warden, who is the hostel management, answers first. Then Student
 * Affairs answers, and that makes the pass. The main gate comes last, in gate.c.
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

/* Returns the hall of the student who asks. */
static const char *hallOf(const Records *r, const Exeat *e)
{
    int i = findStudent(r, e->matric);

    return i == -1 ? "" : r->students[i].hall;
}

/*
 * Returns the role that must agree next: ROLE_WARDEN, ROLE_AFFAIRS or ROLE_SECURITY.
 * Returns ROLE_NONE if nobody has to. A hall without a warden skips the first step.
 */
int whoseTurn(const Records *r, const Exeat *e)
{
    if (e->status == ST_APPROVED)
    {
        return ROLE_SECURITY;
    }
    if (e->status != ST_PENDING)
    {
        return ROLE_NONE;
    }
    if (e->hostelBy[0] == '\0' && hallHasWarden(r, hallOf(r, e)))
    {
        return ROLE_WARDEN;
    }
    return ROLE_AFFAIRS;
}

/* Fills in one step. by: "" if nobody has agreed yet. */
static void setStep(Step *step, int state, const char *by, time_t when)
{
    step->state = state;
    copyText(step->by, sizeof step->by, by);
    step->when = when;
}

/* Finds out what has happened at each of the three places. */
void readSteps(const Records *r, const Exeat *e, Step steps[PLACES])
{
    int turn = whoseTurn(r, e);

    if (e->hostelBy[0] != '\0')
    {
        setStep(&steps[PL_HOSTEL], SP_DONE, e->hostelBy, e->hostelAt);
    }
    else
    {
        setStep(&steps[PL_HOSTEL], turn == ROLE_WARDEN ? SP_WAITS : SP_SKIPPED, "", 0);
    }

    if (e->status == ST_PENDING)
    {
        setStep(&steps[PL_AFFAIRS], turn == ROLE_AFFAIRS ? SP_WAITS : SP_LATER, "", 0);
    }
    else
    {
        setStep(&steps[PL_AFFAIRS], SP_DONE, e->decidedBy, e->decidedAt);
    }

    if (e->exitTime != 0)
    {
        setStep(&steps[PL_GATE], SP_DONE, e->letOutBy, e->exitTime);
    }
    else
    {
        setStep(&steps[PL_GATE], turn == ROLE_SECURITY ? SP_WAITS : SP_LATER, "", 0);
    }
}

/* Returns the name of a place, such as "Hostel". */
const char *placeName(int place)
{
    static const char *names[PLACES] = { "Hostel", "Student Affairs", "Main gate" };

    return place >= 0 && place < PLACES ? names[place] : "?";
}

/* Returns 1 if it is this staff member's turn to approve or refuse, or 0 if not. */
int canDecide(const Records *r, const Exeat *e, const Staff *who)
{
    if (e->status != ST_PENDING || who->role != whoseTurn(r, e))
    {
        return 0;
    }
    return who->role != ROLE_WARDEN || strcmp(hallOf(r, e), who->hall) == 0;
}

/* Returns 1 if this staff member may answer a student who asks for more time. */
int canGiveTime(const Exeat *e, const Staff *who)
{
    return e->moreTime != 0 && who->role == ROLE_AFFAIRS;
}

/* Returns how many answers are waiting for this staff member. */
int countPending(const Records *r, const Staff *who)
{
    int total = 0;
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        total += canDecide(r, &r->exeats[i], who) || canGiveTime(&r->exeats[i], who);
    }
    return total;
}

/*
 * Approves a request. When the hostel approves, the request goes on to Student Affairs.
 * When Student Affairs approves, the student gets the PIN and the guardian gets the dates.
 * Returns ALLOWED, or NOT_YOURS if it is not this person's turn.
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
    if (who->role == ROLE_WARDEN)
    {
        strcpy(e->hostelBy, who->id);
        e->hostelAt = now;
        return saveExeats(r) ? ALLOWED : NOT_SAVED;     /* no pass yet */
    }

    makePin(r, e->pin);
    e->status = ST_APPROVED;
    strcpy(e->decidedBy, who->id);
    e->decidedAt = now;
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

/*
 * Refuses a request, at the hostel or at Student Affairs. That ends it. The student
 * gets the reason, and the guardian, who knows about the request, is told too.
 */
int refuseExeat(Records *r, int id, const Staff *who, const char *why, time_t now)
{
    const Student *s;
    Exeat *e;
    char   message[MESSAGE_SIZE];
    int    i = findExeat(r, id);

    if (i == -1 || !canDecide(r, &r->exeats[i], who))
    {
        return NOT_YOURS;
    }
    if (why[0] == '\0')
    {
        return WHY_MISSING;
    }

    e = &r->exeats[i];
    e->status = ST_REFUSED;
    strcpy(e->decidedBy, who->id);
    e->decidedAt = now;
    copyText(e->note, sizeof e->note, why);
    if (!saveExeats(r))
    {
        return NOT_SAVED;
    }

    s = &r->students[findStudent(r, e->matric)];
    sprintf(message, "Exeat refused for %s: %s, to %s. %s did not approve it.", s->name, typeName(e->type),
            e->destination, who->role == ROLE_WARDEN ? "The hostel" : "Student Affairs");
    sendNotice(r, s, message, now);
    return ALLOWED;
}

/*
 * Answers a student who asked for more time. The student is out already, so this needs
 * one answer only, from Student Affairs.
 * agreed: 1 moves the return time and tells the guardian, 0 leaves it as it was.
 */
int decideMoreTime(Records *r, int id, const Staff *who, int agreed, time_t now)
{
    const Student *s;
    Exeat *e;
    char   message[MESSAGE_SIZE];
    char   back[20];
    int    i = findExeat(r, id);

    if (i == -1 || !canGiveTime(&r->exeats[i], who))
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
