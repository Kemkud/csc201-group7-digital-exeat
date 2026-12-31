/*
 * trail.h
 * Declares the trail of one trip: the places where the student has been.
 */
#ifndef TRAIL_H
#define TRAIL_H

#include <time.h>

#define MAX_PLACES 240

enum Source { FROM_GATE = 1, FROM_PHONE, FROM_STUDENT };

typedef struct {
    time_t when;
    double lat;
    double lng;
    double km;                      /* the closest point of the road, counted from the school */
    double away;                    /* how far the student is from that point, in km          */
    int    source;                  /* the gate, the phone, or the student who said it        */
} Place;

typedef struct {
    Place places[MAX_PLACES];       /* the oldest first */
    int   count;
} Trail;

void loadTrail(int id, Trail *t);
int  saveTrail(int id, const Trail *t);
void deleteTrail(int id);
void addPlace(Trail *t, const Place *p);

#endif
