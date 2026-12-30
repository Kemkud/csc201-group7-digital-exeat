/*
 * lists.h
 * Declares the functions that print the records as tables.
 */
#ifndef LISTS_H
#define LISTS_H

#include "../core/models.h"

void listPending(const Records *r, const Staff *who);
void listOut(const Records *r, const char *hall);
void listOverdue(const Records *r);
void listHistory(const Records *r, const char *matric);
void listMessages(const Records *r);
void listMoves(const Records *r);
void listStudents(const Records *r);
void listStaff(const Records *r);
void listClosed(const Records *r);
void showReport(const Records *r);

#endif
