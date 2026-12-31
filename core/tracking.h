/*
 * tracking.h
 * Declares what happens to a student's location from the gate until the return.
 */
#ifndef TRACKING_H
#define TRACKING_H

#include "models.h"
#include "trail.h"

/* One reading from a phone */
typedef struct {
    time_t when;
    double lat;
    double lng;
    double metres;                  /* the real place is within this distance */
} Reading;

void startTracking(Exeat *e, time_t now);
void endTracking(Exeat *e, time_t now);
void forgetPlaces(Exeat *e);

int  shareLocation(Records *r, const Student *s, int id, int sharing);
int  recordReadings(Records *r, const Student *s, int id, const Reading list[], int count, time_t now);
int  recordByHand(Records *r, const Student *s, int id, const char *stop, time_t now);
void notePlace(Records *r, Exeat *e, Trail *t, time_t when, double lat, double lng, int source);

int  findByKey(const Records *r, const char *key, time_t now);

#endif
