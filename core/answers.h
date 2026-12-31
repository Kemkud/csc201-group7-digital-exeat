/*
 * answers.h
 * The answers that the rules can give, and the names of types and statuses.
 */
#ifndef ANSWERS_H
#define ANSWERS_H

enum Answer {
    ALLOWED,
    /* applying */
    ACADEMIC_HOLD, DISCIPLINARY_HOLD, OPEN_EXEAT, HOME_LIMIT, SHORT_NOTICE, DATE_PASSED,
    RETURN_FIRST, NOT_SAME_DAY, NOT_OVERNIGHT, CLOSED_PERIOD, ASKED_TOO_OFTEN, LIST_FULL,
    /* deciding and cancelling */
    NOT_YOURS, NOTHING_TO_CANCEL, NOT_OUT, NOT_LATER, WHY_MISSING,
    /* the gate */
    NOT_USABLE, NOT_APPROVED, NOT_TODAY,
    /* records and passwords */
    NOT_FOUND, MISSING, BAD_ID, TAKEN, BAD_PHONE, BAD_EMAIL, BAD_DATES, LAST_ONE, NOT_FINISHED,
    WRONG_LOGIN, WRONG_PASSWORD, PASSWORD_LENGTH, NOT_SAVED,
    /* following a trip */
    NO_TOWN, TOO_FAR, NOT_TRAVELLING, NOT_SHARED, NOT_EXACT, NOT_ON_ROAD
};

const char *answerText(int answer);

const char *typeName(int type);
const char *statusName(int status);
const char *roleName(int role);
const char *deliveryName(int delivery);
int         typeFromName(const char *name);
int         statusFromName(const char *name);
int         roleFromName(const char *name);
int         deliveryFromName(const char *name);

#endif
