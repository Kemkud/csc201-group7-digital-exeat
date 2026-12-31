/*
 * sample.c
 * Fills the program with made-up people, so it can be tried without real records.
 * Every date is worked out from today, so the sample never gets old: there are
 * always students on the road, one who is late, and requests that are waiting.
 */
#include <string.h>
#include "sample.h"
#include "auth.h"
#include "dates.h"
#include "pretend.h"
#include "records.h"
#include "requests.h"
#include "tracking.h"

#define MINUTE 60

#define HOUR 3600
#define DAYS (24 * HOUR)

/* Adds one student. hold: 0 for none, 'A' for academic, 'D' for disciplinary. */
static void student(Records *r, const char *matric, const char *name, const char *hall,
                    const char *guardian, const char *phone, char hold)
{
    Student *s = &r->students[r->studentCount];

    strcpy(s->matric, matric);
    strcpy(s->name, name);
    strcpy(s->hall, hall);
    strcpy(s->guardianName, guardian);
    strcpy(s->guardianPhone, phone);
    s->academicHold = hold == 'A';
    s->disciplinaryHold = hold == 'D';
    r->studentCount++;
}

/* Adds one staff member. */
static void staff(Records *r, const char *id, const char *name, int role, const char *hall)
{
    Staff *who = &r->staff[r->staffCount];

    strcpy(who->id, id);
    strcpy(who->name, name);
    strcpy(who->hall, hall);
    who->role = role;
    r->staffCount++;
}

/* Adds one exeat and returns it, so the caller can fill in what happened to it. */
static Exeat *exeat(Records *r, const char *matric, int type, const char *destination, const char *town,
                    const char *reason, time_t leaveAt, time_t returnBy, int status)
{
    Exeat *e = &r->exeats[r->exeatCount];

    e->id = r->exeatCount + 1;
    e->type = type;
    e->sentAt = leaveAt - 3 * DAYS;
    e->leaveAt = leaveAt;
    e->returnBy = returnBy;
    e->status = status;
    strcpy(e->matric, matric);
    strcpy(e->destination, destination);
    strcpy(e->town, town);
    strcpy(e->reason, reason);
    r->exeatCount++;
    return e;
}

/* The hostel approves a request, two hours after it was sent. */
static void hostelApproves(Exeat *e, const char *warden)
{
    strcpy(e->hostelBy, warden);
    e->hostelAt = e->sentAt + 2 * HOUR;
}

/* Fills in who approved a trip, and the times at the gate. 0 means not yet. */
static void trip(Exeat *e, const char *pin, const char *warden, time_t out, time_t in)
{
    hostelApproves(e, warden);
    strcpy(e->decidedBy, "SA01");
    e->decidedAt = e->sentAt + 5 * HOUR;
    strcpy(e->pin, pin);
    strcpy(e->letOutBy, "SEC01");
    strcpy(e->letInBy, in != 0 ? "SEC01" : "");
    e->exitTime = out;
    e->returnTime = in;
}

/*
 * Fills in where a student who is out has been until now.
 * turned: when the way back began, or 0 if it has not begun.
 * seen:   when the phone was heard for the last time.
 */
static void onTheRoad(Records *r, Exeat *e, time_t turned, time_t seen)
{
    e->sharing = SH_PRETEND;
    startTracking(e, e->exitTime);
    pretendTrip(r, e, turned, seen);
}

/* Replaces all records with the made-up ones. */
void loadSample(Records *r, time_t now)
{
    time_t today = startOfDay(now);
    char   password[sizeof r->staff[0].password];
    Exeat *e;
    int    i;

    memset(r, 0, sizeof *r);

    student(r, "CSC/24/0101", "Aisha Bello",   "Hall 2", "Mrs Bello",  "08000000101", 0);
    student(r, "CSC/24/0102", "Tunde Ojo",     "Hall 1", "Mr Ojo",     "08000000102", 'D');
    student(r, "MCB/23/0045", "Maryam Sanni",  "Hall 2", "Mr Sanni",   "08000000103", 0);
    student(r, "ECO/24/0078", "Ibrahim Lawal", "Hall 1", "Mrs Lawal",  "08000000104", 0);
    student(r, "MAC/22/0019", "Zainab Yusuf",  "Hall 2", "Mr Yusuf",   "08000000105", 0);
    student(r, "ACC/25/0133", "Samuel Eze",    "Hall 1", "Mrs Eze",    "08000000106", 'A');
    student(r, "BCH/23/0061", "Halima Garba",  "Hall 2", "Mr Garba",   "08000000107", 0);
    student(r, "PHY/25/0012", "Daniel Okafor", "Hall 1", "Mrs Okafor", "08000000108", 0);
    student(r, "BIO/23/0034", "Fatima Idris",  "Hall 2", "Mrs Idris",  "08000000109", 0);
    student(r, "POL/22/0051", "Emeka Nwosu",   "Hall 1", "Mr Nwosu",   "08000000110", 0);
    student(r, "MTH/24/0019", "Kunle Adebisi", "Hall 1", "Mr Adebisi", "08000000111", 0);

    staff(r, "W01",   "Mr Yusuf Hassan",    ROLE_WARDEN,   "Hall 1");
    staff(r, "W02",   "Mrs Folake Adeyemi", ROLE_WARDEN,   "Hall 2");
    staff(r, "SA01",  "Mrs Kemi Adebayo",   ROLE_AFFAIRS,  "");
    staff(r, "SEC01", "Mr Danladi Musa",    ROLE_SECURITY, "");

    /* Everybody has the same password, so it is protected once and copied. */
    protectPassword(SAMPLE_PASSWORD, password, sizeof password);
    for (i = 0; i < r->studentCount; i++)
    {
        strcpy(r->students[i].password, password);
    }
    for (i = 0; i < r->staffCount; i++)
    {
        strcpy(r->staff[i].password, password);
    }

    /* Trips that are over */
    e = exeat(r, "MCB/23/0045", HOME, "Ibadan", "Ibadan", "Family event",
              today - 40 * DAYS + 15 * HOUR, today - 38 * DAYS + 18 * HOUR, ST_RETURNED);
    trip(e, "482913", "W02", e->leaveAt + 20 * 60, e->returnBy - 75 * 60);

    e = exeat(r, "ECO/24/0078", DAY, "Osogbo town", "Osogbo", "Bank visit",
              today - 19 * DAYS + 10 * HOUR, today - 19 * DAYS + 17 * HOUR, ST_RETURNED_LATE);
    trip(e, "620174", "W01", e->leaveAt + 15 * 60, e->returnBy + 150 * 60);

    e = exeat(r, "CSC/24/0101", DAY, "Osogbo town", "Osogbo", "Buy textbooks",
              today - 18 * DAYS + 9 * HOUR, today - 18 * DAYS + 16 * HOUR, ST_RETURNED);
    trip(e, "915360", "W02", e->leaveAt + 5 * 60, e->returnBy - 50 * 60);

    e = exeat(r, "MAC/22/0019", DAY, "Ilesa", "Ilesa", "Visit an aunt",
              today - 16 * DAYS + 8 * HOUR, today - 16 * DAYS + 18 * HOUR, ST_RETURNED);
    trip(e, "304871", "W02", e->leaveAt + 20 * 60, e->returnBy - 25 * 60);

    e = exeat(r, "PHY/25/0012", DAY, "Osogbo town", "Osogbo", "Meet a friend",
              today - 14 * DAYS + 12 * HOUR, today - 14 * DAYS + 17 * HOUR, ST_REFUSED);
    strcpy(e->decidedBy, "W01");
    e->decidedAt = e->sentAt + 2 * HOUR;
    strcpy(e->note, "There is a hall inspection that day.");

    /* Out, and late since yesterday evening. The program flags this one by itself. */
    e = exeat(r, "ECO/24/0078", HOME, "Lagos", "Lagos Mainland", "Sister's graduation",
              today - 4 * DAYS + 9 * HOUR, today - 1 * DAYS + 18 * HOUR, ST_OUT);
    trip(e, "773028", "W01", e->leaveAt + 10 * 60, 0);
    onTheRoad(r, e, now - 140 * MINUTE, now);

    /* Out, on time, and asking for one more day */
    e = exeat(r, "BCH/23/0061", HOME, "Ilorin", "Ilorin", "Visit my parents",
              today - 1 * DAYS + 10 * HOUR, today + 1 * DAYS + 18 * HOUR, ST_OUT);
    trip(e, "158642", "W02", e->leaveAt + 35 * 60, 0);
    e->moreTime = e->returnBy + 1 * DAYS;
    strcpy(e->moreWhy, "The bus back is full until the next day.");
    onTheRoad(r, e, 0, now);

    /* On the way to Akure */
    e = exeat(r, "BIO/23/0034", HOME, "Akure", "Akure", "Visit my aunt",
              now - 90 * MINUTE, today + 2 * DAYS + 18 * HOUR, ST_OUT);
    trip(e, "264907", "W02", now - 75 * MINUTE, 0);
    onTheRoad(r, e, 0, now);

    /* On the way to Abuja, but the phone has been silent for a while */
    e = exeat(r, "POL/22/0051", HOME, "Abuja", "Abuja", "Brother's wedding",
              now - 7 * HOUR, today + 3 * DAYS + 18 * HOUR, ST_OUT);
    trip(e, "539716", "W01", now - 390 * MINUTE, 0);
    onTheRoad(r, e, 0, now - 50 * MINUTE);
    e->sharing = SH_PHONE;

    /* On the way back from Ibadan, but too far away to be back in time */
    e = exeat(r, "MTH/24/0019", HOME, "Ibadan", "Ibadan", "Family event",
              now - 27 * HOUR, now + 50 * MINUTE - now % (10 * MINUTE), ST_OUT);
    trip(e, "871450", "W01", now - 26 * HOUR, 0);
    onTheRoad(r, e, now - 45 * MINUTE, now);

    /* The hostel has approved this one, so it waits for Student Affairs */
    e = exeat(r, "MAC/22/0019", HOME, "Abuja", "Abuja", "Cousin's wedding",
              today + 9 * DAYS + 9 * HOUR, today + 12 * DAYS + 18 * HOUR, ST_PENDING);
    e->sentAt = now - 3 * HOUR;
    hostelApproves(e, "W02");

    /* And this one still waits for the hostel */
    e = exeat(r, "PHY/25/0012", DAY, "Osogbo town", "Osogbo", "Repair my laptop",
              today + 1 * DAYS + 10 * HOUR, today + 1 * DAYS + 16 * HOUR, ST_PENDING);
    e->sentAt = now - 1 * HOUR;

    /* The guardians of these two were told at once. All older messages are gone. */
    memset(r->notices, 0, sizeof r->notices);
    r->noticeCount = 0;
    tellAboutRequest(r, &r->students[findStudent(r, "MAC/22/0019")], e - 1);
    tellAboutRequest(r, &r->students[findStudent(r, "PHY/25/0012")], e);
}
