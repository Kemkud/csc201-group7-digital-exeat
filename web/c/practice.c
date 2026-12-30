/*
 * practice.c
 * Every visitor who wants to try the website gets a practice copy: a private set of
 * made-up people. Nobody can spoil anybody else's copy, and no guardian is really
 * contacted. In a practice copy the clock can be moved forward, so a trip of three
 * days, or a late return, can be shown in one minute.
 */
#include <stdio.h>
#include <stdlib.h>
#include "practice.h"
#include "form.h"
#include "json.h"
#include "../../core/dates.h"
#include "../../core/platform.h"
#include "../../core/sample.h"
#include "../../core/status.h"
#include "../../core/storage.h"

#define MOST_AHEAD (90L * 24 * 3600)    /* 90 days */

static int  practice = 0;           /* 1 in a practice copy, 0 on the real website */
static long ahead = 0;              /* how far the clock has been moved, in seconds */

/* Says which kind of website this is, before anything is loaded. */
void setPractice(int on)
{
    practice = on;
}

int isPractice(void)
{
    return practice;
}

long practiceAhead(void)
{
    return ahead;
}

/* Moves the clock and remembers it, in case the website goes to sleep. */
static void setAhead(long seconds)
{
    char text[24];

    ahead = seconds;
    setClockAhead(ahead);
    sprintf(text, "%ld\n", ahead);
    writeFile("practice.txt", text);
}

/* Fills this copy with the made-up people. */
static int fillWithSample(Records *r)
{
    loadSample(r, timeNow());
    updateStatuses(r, timeNow());
    return saveAll(r);
}

/* Opens a practice copy. Returns 1 if it is ready, or 0 if it could not be saved. */
int loadPractice(Records *r)
{
    char text[24];

    if (readFile("practice.txt", text, sizeof text) == -1)
    {
        setAhead(0);                        /* a new copy */
        return fillWithSample(r);
    }
    ahead = atol(text);
    setClockAhead(ahead);
    return loadAll(r) == 1;
}

/* Moves the clock forward by a number of hours, and does what time does. */
int doClock(Request *q)
{
    int hours = getNumber("hours");

    if (hours < 1 || hours > 24 || ahead + hours * 3600L > MOST_AHEAD)
    {
        jsonOpen(NULL, '{');
        jsonYesNo("ok", 0);
        jsonText("message", "The practice clock cannot go further. Start again instead.");
        jsonClose('}');
        return 200;
    }
    setAhead(ahead + hours * 3600L);
    q->now = timeNow();
    updateStatuses(q->r, q->now);
    return showPeople(q);
}

/* Starts again with the same made-up people and the real time. */
int doAgain(Request *q)
{
    setAhead(0);
    fillWithSample(q->r);
    q->now = timeNow();
    return showPeople(q);
}

/* Draws the QR code that lets another phone join this practice copy. */
int doQr(Request *q)
{
    char link[160];

    (void)q;
    getField("link", link, sizeof link);
    jsonOpen(NULL, '{');
    jsonYesNo("ok", 1);
    putQr("qr", link);
    jsonClose('}');
    return 200;
}
