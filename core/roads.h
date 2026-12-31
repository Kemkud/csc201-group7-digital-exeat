/*
 * roads.h
 * Declares the road from the school to a town, and the functions that measure it.
 */
#ifndef ROADS_H
#define ROADS_H

#include "towns.h"

#define SCHOOL_NAME "Fountain University"
#define SCHOOL_LAT  7.7440
#define SCHOOL_LNG  4.5455

#define MAX_POINTS 1400
#define MAX_STOPS    18

typedef struct {
    double lat;
    double lng;
    double km;                      /* how far it is from the school, along the road */
} Point;

/* A place with a name on the road: the school, a town on the way, or the town at the end */
typedef struct {
    const char *name;
    int         at;                 /* where it is in the list of points */
    double      km;
} Stop;

typedef struct {
    Point  points[MAX_POINTS];      /* the school comes first, and the town last */
    int    count;
    Stop   stops[MAX_STOPS];        /* in the same order */
    int    stopCount;
    double km;                      /* the whole road, one way */
} Road;

const Road *roadTo(const char *town);
int         nearestPoint(const Road *road, double lat, double lng);
Point       pointAt(const Road *road, double km);
double      kmBetween(double lat1, double lng1, double lat2, double lng2);
const Town *nearestTown(double lat, double lng);

#endif
