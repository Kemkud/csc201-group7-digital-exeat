/*
 * map.c
 * Everything about the map: the roads, the places that phones send, and who sees what.
 * Student Affairs sees every student who is out. A guardian sees one trip, with a key.
 */
#include <stdio.h>
#include <string.h>
#include "map.h"
#include "form.h"
#include "json.h"
#include "practice.h"
#include "../../core/answers.h"
#include "../../core/dates.h"
#include "../../core/journey.h"
#include "../../core/records.h"
#include "../../core/rules.h"
#include "../../core/tracking.h"

#define MOST_READINGS 40            /* how many places a phone may send at once */

/* ---- Towns and roads. These are no secret, so everybody may see them. ---- */

/* The towns that a student can choose in the form. */
int showTowns(Request *q)
{
    int i;

    (void)q;
    jsonOpen(NULL, '{');
    jsonYesNo("ok", 1);
    jsonOpen("towns", '[');
    for (i = 0; i < countTowns(); i++)
    {
        jsonOpen(NULL, '{');
        jsonText("name", townAt(i)->name);
        jsonText("state", townAt(i)->state);
        jsonNumber("km", roadTo(townAt(i)->name)->km);
        jsonNumber("time", (double)travelTime(roadTo(townAt(i)->name)->km));
        jsonClose('}');
    }
    jsonClose(']');
    jsonClose('}');
    return 200;
}

/* Writes one place as [north, east]. */
static void putPoint(double lat, double lng)
{
    jsonOpen(NULL, '[');
    jsonNumber(NULL, lat);
    jsonNumber(NULL, lng);
    jsonClose(']');
}

/* One road, as a line that the page can draw on the map. */
int showRoad(Request *q)
{
    char town[24];
    const Road *road;
    int i;

    (void)q;
    getField("town", town, sizeof town);
    road = roadTo(town);
    jsonOpen(NULL, '{');
    jsonYesNo("ok", road != NULL);
    if (road != NULL)
    {
        jsonOpen("points", '[');
        for (i = 0; i < road->count; i++)
        {
            putPoint(road->points[i].lat, road->points[i].lng);
        }
        jsonClose(']');
        jsonOpen("stops", '[');
        for (i = 0; i < road->stopCount; i++)
        {
            jsonOpen(NULL, '{');
            jsonText("name", road->stops[i].name);
            jsonNumber("at", road->stops[i].at);
            jsonClose('}');
        }
        jsonClose(']');
    }
    jsonClose('}');
    return 200;
}

/* ---- One trip ---- */

/* Writes the road map: every stop, with the time on the way there and on the way back. */
static void putStops(const Exeat *e, const Trail *t, const Journey *j)
{
    StopTimes times;
    int i;

    jsonOpen("stops", '[');
    for (i = 0; i < j->road->stopCount; i++)
    {
        readStopTimes(e, t, j, i, &times);
        jsonOpen(NULL, '{');
        jsonText("name", j->road->stops[i].name);
        jsonNumber("km", j->road->stops[i].km);
        jsonNumber("there", (double)times.there);
        jsonText("thereKnown", knownName(times.thereKnown));
        jsonNumber("back", (double)times.back);
        jsonText("backKnown", knownName(times.backKnown));
        jsonClose('}');
    }
    jsonClose(']');
}

/* Writes the places where the student has been: north, east, and 1 after a long silence. */
static void putTrail(const Trail *t)
{
    int i;

    jsonOpen("trail", '[');
    for (i = 0; i < t->count; i++)
    {
        jsonOpen(NULL, '[');
        jsonNumber(NULL, t->places[i].lat);
        jsonNumber(NULL, t->places[i].lng);
        jsonNumber(NULL, i > 0 && isGap(&t->places[i - 1], &t->places[i]));
        jsonClose(']');
    }
    jsonClose(']');
}

/*
 * Writes how far a trip is. It writes nothing for an old exeat that has no town.
 * whole: 1 also writes the road map and the trail, 0 leaves them out.
 */
void putJourney(const Request *q, const Exeat *e, int whole)
{
    const Place *last;
    Trail   t;
    Journey j;
    char    text[100];

    loadTrail(e->id, &t);
    if (!readJourney(e, &t, q->now, &j))
    {
        return;
    }
    jsonOpen("journey", '{');
    jsonText("town", e->town);
    jsonText("stage", stageName(j.stage));
    describeStage(e, &j, text, sizeof text);
    jsonText("title", text);
    describePlace(e, &t, &j, text, sizeof text);
    jsonText("place", text);
    jsonNumber("km", j.km);
    jsonNumber("road", j.road->km);
    jsonNumber("seen", (double)j.seen);
    jsonNumber("arrives", (double)j.arrives);
    jsonNumber("leaveBy", (double)j.leaveBy);
    jsonNumber("wayBack", (double)travelTime(j.km));
    jsonNumber("speed", BUS_SPEED);
    jsonYesNo("tooLate", j.tooLate);
    jsonYesNo("offRoad", j.away > OFF_ROAD_KM);
    if (t.count > 0)
    {
        last = &t.places[t.count - 1];
        jsonNumber("lat", last->lat);
        jsonNumber("lng", last->lng);
        jsonYesNo("byHand", last->source == FROM_STUDENT);
        jsonNumber("at", nearestPoint(j.road, last->lat, last->lng));
        jsonYesNo("heard", t.count > 1);    /* 0 while only the gate has seen the student */
    }
    if (whole)
    {
        putStops(e, &t, &j);
        putTrail(&t);
    }
    jsonClose('}');
}

/* Writes what the map needs to know about a trip, apart from the journey itself. */
static void putTrip(const Request *q, const Exeat *e)
{
    const Student *s = &q->r->students[findStudent(q->r, e->matric)];
    char late[24] = "";

    if (e->exitTime != 0 && hoursLate(e, q->now) > 0)
    {
        formatHours(hoursLate(e, q->now), late, sizeof late);
    }
    jsonNumber("id", e->id);
    jsonText("name", s->name);
    jsonText("destination", e->destination);
    jsonText("status", statusName(e->status));
    jsonNumber("leaveAt", (double)e->leaveAt);
    jsonNumber("exitTime", (double)e->exitTime);
    jsonNumber("returnBy", (double)e->returnBy);
    jsonNumber("returnTime", (double)e->returnTime);
    jsonText("late", late);
    jsonYesNo("sharing", e->sharing != SH_OFF);
}

/* Writes what only Student Affairs may see next to a trip. */
static void putContact(const Request *q, const Exeat *e)
{
    const Student *s = &q->r->students[findStudent(q->r, e->matric)];

    jsonText("matric", s->matric);
    jsonText("hall", s->hall);
    jsonText("guardian", s->guardianName);
    jsonText("phone", s->guardianPhone);
    jsonText("key", e->key);
}

/* Student Affairs: every student who is out, for the map. */
int showJourneys(Request *q)
{
    const Exeat *e;
    int i;

    jsonOpen(NULL, '{');
    jsonYesNo("ok", 1);
    jsonNumber("now", (double)q->now);
    jsonOpen("trips", '[');
    for (i = 0; i < q->r->exeatCount; i++)
    {
        e = &q->r->exeats[i];
        if (e->status == ST_OUT || e->status == ST_OVERDUE)
        {
            jsonOpen(NULL, '{');
            putTrip(q, e);
            putContact(q, e);
            putJourney(q, e, 0);
            jsonClose('}');
        }
    }
    jsonClose(']');
    jsonClose('}');
    return 200;
}

/* Student Affairs: one trip with its road map. */
int showJourney(Request *q)
{
    int i = findExeat(q->r, getNumber("id"));

    jsonOpen(NULL, '{');
    jsonYesNo("ok", i != -1);
    jsonNumber("now", (double)q->now);
    if (i != -1)
    {
        jsonOpen("trip", '{');
        putTrip(q, &q->r->exeats[i]);
        putContact(q, &q->r->exeats[i]);
        putJourney(q, &q->r->exeats[i], 1);
        jsonClose('}');
    }
    jsonClose('}');
    return 200;
}

/* The guardian: the one trip that the key opens. No PIN, no matric number, no phone number. */
int showTrack(Request *q)
{
    char key[40];
    int  i;

    getField("key", key, sizeof key);
    i = findByKey(q->r, key, q->now);
    jsonOpen(NULL, '{');
    jsonYesNo("ok", i != -1);
    jsonNumber("now", (double)q->now);
    if (i == -1)
    {
        jsonText("message", "This page is closed. It works from the time a student leaves until one day after the return.");
        jsonClose('}');
        return 404;
    }
    jsonOpen("trip", '{');
    putTrip(q, &q->r->exeats[i]);
    putJourney(q, &q->r->exeats[i], 1);
    jsonClose('}');
    jsonClose('}');
    return 200;
}

/* ---- What the student's phone sends ---- */

/* Switches the sharing on or off. In a practice copy a made-up phone can do the travelling. */
int doShare(Request *q)
{
    int on = getNumber("on");
    int sharing = on == 0 ? SH_OFF : on == SH_PRETEND && isPractice() ? SH_PRETEND : SH_PHONE;

    return reply(shareLocation(q->r, q->student, getNumber("id"), sharing),
                 on ? "You are sharing your location." : "You stopped sharing your location.");
}

/*
 * Reads the places in the form. Each one is four numbers: north, east, how exact it is in
 * metres, and how many seconds ago it was. There is a ; between two places.
 * Returns how many were read.
 */
static int readReadings(Reading list[], time_t now)
{
    char    text[2400];
    char   *place = text;
    double  age;
    int     count = 0;

    getRaw("places", text, sizeof text);
    while (place != NULL && count < MOST_READINGS &&
           sscanf(place, "%lf,%lf,%lf,%lf", &list[count].lat, &list[count].lng, &list[count].metres, &age) == 4)
    {
        if (list[count].lat >= -90 && list[count].lat <= 90 && list[count].lng >= -180 && list[count].lng <= 180 &&
            list[count].metres >= 0 && age >= 0 && age < 1000000)
        {
            list[count].when = now - (time_t)age / 60 * 60;
            count++;
        }
        place = strchr(place, ';');
        if (place != NULL)
        {
            place++;
        }
    }
    return count;
}

/* The phone says where it is, or where it has been while there was no network. */
int doWhere(Request *q)
{
    Reading list[MOST_READINGS];
    int     count = readReadings(list, q->now);

    return reply(recordReadings(q->r, q->student, getNumber("id"), list, count, q->now), "Saved.");
}

/* The student says it by hand. */
int doCheckIn(Request *q)
{
    char stop[24];

    getField("stop", stop, sizeof stop);
    return reply(recordByHand(q->r, q->student, getNumber("id"), stop, q->now), "Saved. Your guardian can see it.");
}
