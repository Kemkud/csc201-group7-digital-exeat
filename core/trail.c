/*
 * trail.c
 * Keeps the places where a student has been on one trip. Every trip has a file of its
 * own, such as trail-12.txt for exeat number 12, with one place on each line.
 */
#include <stdio.h>
#include <string.h>
#include "trail.h"
#include "platform.h"
#include "roads.h"

#define SAME_PLACE 0.15             /* km: closer than this counts as not moving */
#define LINE_SIZE    64

static char text[MAX_PLACES * LINE_SIZE];       /* the file that is being read or written */

/* Writes the name of a trip's file. */
static void nameFile(int id, char out[24])
{
    sprintf(out, "trail-%d.txt", id);
}

/* Loads the trail of a trip. It is empty if there is no file yet. */
void loadTrail(int id, Trail *t)
{
    char  name[24];
    char *line = text;
    Place p;
    double when;

    t->count = 0;
    nameFile(id, name);
    if (readFile(name, text, sizeof text) == -1)
    {
        return;
    }
    while (line != NULL && t->count < MAX_PLACES &&
           sscanf(line, "%lf %lf %lf %lf %lf %d", &when, &p.lat, &p.lng, &p.km, &p.away, &p.source) == 6)
    {
        p.when = (time_t)when;
        t->places[t->count] = p;
        t->count++;
        line = strchr(line, '\n');
        if (line != NULL)
        {
            line++;
        }
    }
}

/* Saves the trail of a trip. Returns 1 if it was saved, or 0 if it was not. */
int saveTrail(int id, const Trail *t)
{
    const Place *p;
    char name[24];
    int  used = 0;
    int  i;

    text[0] = '\0';
    for (i = 0; i < t->count; i++)
    {
        p = &t->places[i];
        used += snprintf(text + used, LINE_SIZE, "%.0f %.5f %.5f %.2f %.2f %d\n",
                         (double)p->when, p->lat, p->lng, p->km, p->away, p->source);
    }
    nameFile(id, name);
    return writeFile(name, text);
}

/* Deletes everything about where a student has been on a trip. */
void deleteTrail(int id)
{
    char name[24];

    nameFile(id, name);
    deleteFile(name);
}

/* Returns 1 if two places are so close that the student has not really moved. */
static int isClose(const Place *a, const Place *b)
{
    return kmBetween(a->lat, a->lng, b->lat, b->lng) < SAME_PLACE;
}

/* Makes room in a full trail: every second place goes, so its shape stays the same. */
static void thinOut(Trail *t)
{
    int kept = 1;
    int i;

    for (i = 2; i < t->count; i += 2)
    {
        t->places[kept] = t->places[i];
        kept++;
    }
    t->count = kept;
}

/*
 * Adds a place to the end of a trail.
 * One place a minute is enough. A student who stays somewhere gets only two places:
 * when the stay began, and the latest time.
 */
void addPlace(Trail *t, const Place *p)
{
    int last = t->count - 1;

    if (last >= 1 && (p->when == t->places[last].when ||
                      (isClose(p, &t->places[last]) && isClose(p, &t->places[last - 1]))))
    {
        t->places[last] = *p;
        return;
    }
    if (t->count == MAX_PLACES)
    {
        thinOut(t);
    }
    t->places[t->count] = *p;
    t->count++;
}
