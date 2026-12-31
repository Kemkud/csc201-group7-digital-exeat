/*
 * gate.h
 * Declares the functions that security uses at the main gate.
 */
#ifndef GATE_H
#define GATE_H

#include "models.h"

void makePin(const Records *r, char pin[7]);
int  findByPin(const Records *r, const char *pin);
int  findByMatric(const Records *r, const char *matric);
int  whyNoPass(const Records *r, const char *matric);
int  checkPass(const Exeat *e, time_t now);
int  letOut(Records *r, int id, const Staff *who, time_t now);
int  letIn(Records *r, int id, const Staff *who, time_t now);

#endif
