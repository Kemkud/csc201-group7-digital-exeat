/*
 * map.h
 * Declares the functions that write where students are.
 */
#ifndef MAP_H
#define MAP_H

#include "views.h"

void putJourney(const Request *q, const Exeat *e, int whole);

int showTowns(Request *q);
int showRoad(Request *q);
int showJourneys(Request *q);
int showJourney(Request *q);
int showTrack(Request *q);

int doShare(Request *q);
int doWhere(Request *q);
int doCheckIn(Request *q);

#endif
