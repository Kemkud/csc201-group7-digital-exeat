/*
 * notify.h
 * Declares the functions that tell guardians what is happening.
 */
#ifndef NOTIFY_H
#define NOTIFY_H

#include "models.h"

#define MESSAGE_SIZE 240

void sendNotice(Records *r, const Student *s, const char *message, time_t now);
void markNotice(Records *r, int id, int delivery);
void maskPhone(const char *phone, char out[16]);

#endif
