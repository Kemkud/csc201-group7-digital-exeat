/*
 * towns.h
 * Declares the table of towns.
 */
#ifndef TOWNS_H
#define TOWNS_H

typedef struct {
    const char *name;
    const char *state;
    double      lat;                /* degrees north */
    double      lng;                /* degrees east  */
    const char *before;             /* the town before it on the way from the school, or "" */
    const char *steps;              /* the road from there, two letters for each step      */
} Town;

int         countTowns(void);
const Town *townAt(int i);
const Town *findTown(const char *name);

#endif
