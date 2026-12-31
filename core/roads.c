/*
 * roads.c
 * Builds the road from the school to a town, and measures distances.
 *
 * In towns.c every step of a road is two letters: first how far it goes north or south,
 * then how far it goes east or west. A to Z are 1 to 26 units north or east, a to z are
 * 1 to 26 units south or west, and 0 is no change. One unit is about 55 metres.
 */
#include <math.h>
#include <string.h>
#include "roads.h"

#define UNIT          0.0005        /* in degrees */
#define KM_PER_DEGREE 111.0
#define PI            3.14159265

static Road road;                   /* the road that was asked for last */
static const Town *leadsTo = NULL;  /* the town at its end              */

/*
 * Returns the distance between two places in km, in a straight line.
 * A degree to the east is shorter away from the equator. cos() works out how much.
 */
double kmBetween(double lat1, double lng1, double lat2, double lng2)
{
    double north = (lat2 - lat1) * KM_PER_DEGREE;
    double east = (lng2 - lng1) * KM_PER_DEGREE * cos(lat1 * PI / 180);

    return sqrt(north * north + east * east);
}

/* Turns one letter into a number of units. */
static int unitsOf(char letter)
{
    if (letter >= 'A' && letter <= 'Z')
    {
        return letter - 'A' + 1;
    }
    if (letter >= 'a' && letter <= 'z')
    {
        return -(letter - 'a' + 1);
    }
    return 0;
}

/* Adds one point to the end of the road and counts the km. */
static void addPoint(double lat, double lng)
{
    Point       *p = &road.points[road.count];
    const Point *last;

    p->lat = lat;
    p->lng = lng;
    p->km = 0;
    if (road.count > 0)
    {
        last = &road.points[road.count - 1];
        p->km = last->km + kmBetween(last->lat, last->lng, lat, lng);
    }
    road.km = p->km;
    road.count++;
}

/* Gives a name to the last point of the road. */
static void addStop(const char *name)
{
    road.stops[road.stopCount].name = name;
    road.stops[road.stopCount].at = road.count - 1;
    road.stops[road.stopCount].km = road.km;
    road.stopCount++;
}

/*
 * Adds the road to a town. The road to the town before it must come first,
 * so this function calls itself until it reaches the school.
 */
static void addTown(const Town *town)
{
    double lat, lng;
    int    i;

    if (town->before[0] != '\0')
    {
        addTown(findTown(town->before));
    }
    lat = road.points[road.count - 1].lat;
    lng = road.points[road.count - 1].lng;
    for (i = 0; town->steps[i] != '\0'; i += 2)
    {
        lat += unitsOf(town->steps[i]) * UNIT;
        lng += unitsOf(town->steps[i + 1]) * UNIT;
        addPoint(lat, lng);
    }
    addStop(town->name);
}

/*
 * Returns the road from the school to a town, or NULL if the town is not in the table.
 * There is room for one road, so finish with it before you ask for the next one.
 */
const Road *roadTo(const char *town)
{
    const Town *end = findTown(town);

    if (end == NULL)
    {
        return NULL;
    }
    if (end != leadsTo)
    {
        road.count = 0;
        road.stopCount = 0;
        addPoint(SCHOOL_LAT, SCHOOL_LNG);
        addStop(SCHOOL_NAME);
        addTown(end);
        leadsTo = end;
    }
    return &road;
}

/* Returns the position of the point of a road that is closest to a place. */
int nearestPoint(const Road *r, double lat, double lng)
{
    double closest = kmBetween(r->points[0].lat, r->points[0].lng, lat, lng);
    double km;
    int    found = 0;
    int    i;

    for (i = 1; i < r->count; i++)
    {
        km = kmBetween(r->points[i].lat, r->points[i].lng, lat, lng);
        if (km < closest)
        {
            closest = km;
            found = i;
        }
    }
    return found;
}

/* Returns the place on a road that is a number of km from the school. */
Point pointAt(const Road *r, double km)
{
    const Point *a, *b;
    Point  p;
    double part;
    int    i = 1;

    while (i < r->count - 1 && r->points[i].km < km)
    {
        i++;
    }
    a = &r->points[i - 1];
    b = &r->points[i];
    part = (km - a->km) / (b->km - a->km);
    part = part < 0 ? 0 : part > 1 ? 1 : part;
    p.lat = a->lat + (b->lat - a->lat) * part;
    p.lng = a->lng + (b->lng - a->lng) * part;
    p.km = a->km + (b->km - a->km) * part;
    return p;
}

/* Returns the town that is closest to a place. */
const Town *nearestTown(double lat, double lng)
{
    const Town *found = townAt(0);
    int i;

    for (i = 1; i < countTowns(); i++)
    {
        if (kmBetween(townAt(i)->lat, townAt(i)->lng, lat, lng) < kmBetween(found->lat, found->lng, lat, lng))
        {
            found = townAt(i);
        }
    }
    return found;
}
