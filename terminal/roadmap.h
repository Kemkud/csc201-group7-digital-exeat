/*
 * roadmap.h
 * Declares the screens that show where students are.
 */
#ifndef ROADMAP_H
#define ROADMAP_H

#include "../core/models.h"

void readTown(char town[24]);
void myRoadScreen(Records *r, const Exeat *e, const Student *me);
void everybodyScreen(Records *r);

#endif
