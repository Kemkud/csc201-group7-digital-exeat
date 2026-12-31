/*
 * records.h
 * Declares the functions that find, add and change people and closed dates.
 */
#ifndef RECORDS_H
#define RECORDS_H

#include "models.h"

int findStudent(const Records *r, const char *matric);
int findStaff(const Records *r, const char *id);
int findExeat(const Records *r, int id);
int hallHasWarden(const Records *r, const char *hall);
Exeat *findOwnExeat(Records *r, const Student *s, int id);

int validId(const char *id);
int validPhone(const char *phone);
int validEmail(const char *email);

int addStudent(Records *r, const Student *wanted, const char *password);
int editStudent(Records *r, const Student *changed);
int removeStudent(Records *r, const char *matric);
int setHold(Records *r, const char *matric, int academic, int disciplinary);

int addStaff(Records *r, const Staff *wanted, const char *password);
int removeStaff(Records *r, const char *id);

int addClosed(Records *r, const ClosedDate *wanted);
int removeClosed(Records *r, int position);

#endif
