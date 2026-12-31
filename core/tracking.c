/*
 * tracking.c
 * The rules about a student's location.
 *
 *   It is recorded only between the gate and the return, and only while the student shares it.
 *   The student, the guardian and Student Affairs can see it. Nobody else can.
 *   The guardian opens a private page with a key. The page closes a day after the return.
 *   Every place is deleted a week after the return.
 */
#include <stdio.h>
#include <string.h>
#include "tracking.h"
#include "answers.h"
#include "dates.h"
#include "journey.h"
#include "notify.h"
#include "platform.h"
#include "records.h"
#include "rules.h"
#include "storage.h"

#define KEY_LETTERS 22              /* with 64 different signs, nobody can guess it */

/* Returns 1 while a student is between the gate and the return. */
static int isAway(const Exeat *e)
{
    return e->status == ST_OUT || e->status == ST_OVERDUE;
}

/* Makes the secret key of a trip. */
static void makeKey(char key[24])
{
    const char    signs[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    unsigned char random[KEY_LETTERS];
    int i;

    randomBytes(random, KEY_LETTERS);
    for (i = 0; i < KEY_LETTERS; i++)
    {
        key[i] = signs[random[i] % 64];
    }
    key[KEY_LETTERS] = '\0';
}

/* Works out how far along the road a place is, and how far away from it. */
static Place measure(const Exeat *e, time_t when, double lat, double lng, int source)
{
    const Road  *road = roadTo(e->town);
    const Point *closest;
    Place p;

    memset(&p, 0, sizeof p);
    p.when = when;
    p.lat = lat;
    p.lng = lng;
    p.source = source;
    if (road != NULL)
    {
        closest = &road->points[nearestPoint(road, lat, lng)];
        p.km = closest->km;
        p.away = kmBetween(closest->lat, closest->lng, lat, lng);
    }
    return p;
}

/* ---- The gate ---- */

/* Begins a trail at the gate, and makes the key for the guardian. */
void startTracking(Exeat *e, time_t now)
{
    Trail t;
    Place gate = measure(e, now, SCHOOL_LAT, SCHOOL_LNG, FROM_GATE);

    t.count = 0;
    addPlace(&t, &gate);
    saveTrail(e->id, &t);
    makeKey(e->key);
}

/* Ends the trail at the gate, and stops the sharing. */
void endTracking(Exeat *e, time_t now)
{
    Trail t;
    Place gate = measure(e, now, SCHOOL_LAT, SCHOOL_LNG, FROM_GATE);

    loadTrail(e->id, &t);
    addPlace(&t, &gate);
    saveTrail(e->id, &t);
    e->sharing = SH_OFF;
}

/* Deletes everything that says where a student has been on a trip. */
void forgetPlaces(Exeat *e)
{
    deleteTrail(e->id);
    e->key[0] = '\0';
    e->arrivedAt = 0;
    e->sharing = SH_OFF;
}

/* ---- The student ---- */

/* Switches the sharing on or off. It can be on before the student reaches the gate. */
int shareLocation(Records *r, const Student *s, int id, int sharing)
{
    Exeat *e = findOwnExeat(r, s, id);

    if (e == NULL || !isUsable(e))
    {
        return NOT_TRAVELLING;
    }
    e->sharing = sharing;
    return saveExeats(r) ? ALLOWED : NOT_SAVED;
}

/*
 * Adds one place to a trail, and tells the guardian when the student reaches the town.
 * The caller saves the trail, because several places may come together.
 */
void notePlace(Records *r, Exeat *e, Trail *t, time_t when, double lat, double lng, int source)
{
    const Road    *road = roadTo(e->town);
    const Student *s;
    Place p = measure(e, when, lat, lng, source);
    char  message[MESSAGE_SIZE];
    char  arrived[20];

    addPlace(t, &p);
    if (road != NULL && e->arrivedAt == 0 && p.km >= arrivedFrom(road) && p.away <= ARRIVED_KM)
    {
        e->arrivedAt = when;
        saveExeats(r);
        s = &r->students[findStudent(r, e->matric)];
        formatDateTime(when, arrived, sizeof arrived);
        sprintf(message, "%s arrived in %s at %s.", s->name, e->town, arrived);
        sendNotice(r, s, message, when);
    }
}

/*
 * Saves what a phone has measured. A phone without a network keeps its readings and
 * sends them together later, so they can be some minutes or hours old.
 */
int recordReadings(Records *r, const Student *s, int id, const Reading list[], int count, time_t now)
{
    Exeat *e = findOwnExeat(r, s, id);
    Trail  t;
    int    exact = 0;
    int    i;

    if (e == NULL || !isAway(e))
    {
        return NOT_TRAVELLING;
    }
    if (e->sharing != SH_PHONE)
    {
        return NOT_SHARED;
    }

    loadTrail(e->id, &t);
    for (i = 0; i < count; i++)
    {
        if (list[i].metres > WORST_METRES)
        {
            continue;
        }
        exact++;
        if (list[i].when <= now && list[i].when >= e->exitTime &&
            (t.count == 0 || list[i].when >= t.places[t.count - 1].when))
        {
            notePlace(r, e, &t, list[i].when, list[i].lat, list[i].lng, FROM_PHONE);
        }
    }
    if (exact == 0)
    {
        return NOT_EXACT;
    }
    return saveTrail(e->id, &t) ? ALLOWED : NOT_SAVED;
}

/* For a phone that cannot find its place: the student chooses a stop on the road. */
int recordByHand(Records *r, const Student *s, int id, const char *stop, time_t now)
{
    Exeat      *e = findOwnExeat(r, s, id);
    const Road *road;
    const Point *p;
    Trail t;
    int   i;

    if (e == NULL || !isAway(e))
    {
        return NOT_TRAVELLING;
    }
    road = roadTo(e->town);
    for (i = 0; road != NULL && i < road->stopCount; i++)
    {
        if (strcmp(road->stops[i].name, stop) == 0)
        {
            loadTrail(e->id, &t);
            p = &road->points[road->stops[i].at];
            notePlace(r, e, &t, now, p->lat, p->lng, FROM_STUDENT);
            return saveTrail(e->id, &t) ? ALLOWED : NOT_SAVED;
        }
    }
    return NOT_ON_ROAD;
}

/* ---- The guardian ---- */

/*
 * Finds the trip that a key belongs to. Returns its position, or -1.
 * A key works from the gate until a day after the return.
 */
int findByKey(const Records *r, const char *key, time_t now)
{
    const Exeat *e;
    int i;

    for (i = 0; i < r->exeatCount && strlen(key) == KEY_LETTERS; i++)
    {
        e = &r->exeats[i];
        if (strcmp(e->key, key) == 0 && (isAway(e) || now < e->returnTime + LINK_HOURS * 3600L))
        {
            return i;
        }
    }
    return -1;
}
