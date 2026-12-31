/*
 * views.h
 * Declares the functions that write what each kind of user sees.
 */
#ifndef VIEWS_H
#define VIEWS_H

#include "../../core/models.h"

/* One request from a web page: who is asking, and the records it is about */
typedef struct {
    Records       *r;
    int            role;            /* ROLE_NONE if nobody is logged in        */
    const Student *student;         /* the student who is asking, or NULL      */
    const Staff   *staff;           /* the staff member who is asking, or NULL */
    time_t         now;
} Request;

int reply(int answer, const char *done);
int refuse(int code, const char *message);

int showHome(Request *q);
int showStudents(Request *q);
int showStaff(Request *q);
int showMessages(Request *q);
int showHistory(Request *q);
int showPass(Request *q, const Exeat *e, const char *can, const char *message);
int showPeople(Request *q);
int showInbox(Request *q);
void putQr(const char *name, const char *text);

#endif
