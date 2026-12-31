/*
 * practice.h
 * Declares the functions for practice copies of the website.
 */
#ifndef PRACTICE_H
#define PRACTICE_H

#include "views.h"

void setPractice(int on);
int  isPractice(void);
int  loadPractice(Records *r);
long practiceAhead(void);

int  doClock(Request *q);
int  doTravel(Request *q);
int  doAgain(Request *q);
int  doQr(Request *q);

#endif
