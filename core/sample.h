/*
 * sample.h
 * Declares the function that fills the program with made-up people.
 */
#ifndef SAMPLE_H
#define SAMPLE_H

#include "models.h"

#define SAMPLE_PASSWORD "practice123"   /* every made-up person has this password */

void loadSample(Records *r, time_t now);

#endif
