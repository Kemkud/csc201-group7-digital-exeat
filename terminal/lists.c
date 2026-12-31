/*
 * lists.c
 * Prints the records as tables: who is out, who is late, old exeats, messages.
 */
#include <stdio.h>
#include <string.h>
#include "lists.h"
#include "screen.h"
#include "../core/answers.h"
#include "../core/approval.h"
#include "../core/dates.h"
#include "../core/records.h"
#include "../core/reports.h"
#include "../core/rules.h"

/* Returns the student that an exeat belongs to. */
static const Student *studentOf(const Records *r, const Exeat *e)
{
    return &r->students[findStudent(r, e->matric)];
}

/* Prints a date and time in a column of its own. */
static void printTime(time_t t)
{
    char when[20];

    formatDateTime(t, when, sizeof when);
    printColumn(when, 17);
}

/* Lists the requests that are waiting for this staff member. */
void listPending(const Records *r, const Staff *who)
{
    const Exeat *e;
    int i;

    printf("No.  Student          Type      Destination  Leaves           Back by\n");
    for (i = 0; i < r->exeatCount; i++)
    {
        e = &r->exeats[i];
        if (canDecide(r, e, who))
        {
            printf("%-5d", e->id);
            printColumn(studentOf(r, e)->name, 17);
            printColumn(typeName(e->type), 10);
            printColumn(e->destination, 13);
            printTime(e->leaveAt);
            printTime(e->returnBy);
            printf("\n");
        }
    }
}

/* Lists every student who is off campus. An empty hall means all halls. */
void listOut(const Records *r, const char *hall)
{
    const Student *s;
    const Exeat   *e;
    int i;

    printTitle("Who is out now");
    printf("Student          Matric no.   Hall     Destination    Back by          Status\n");
    for (i = 0; i < r->exeatCount; i++)
    {
        e = &r->exeats[i];
        s = studentOf(r, e);
        if ((e->status != ST_OUT && e->status != ST_OVERDUE) ||
            (hall[0] != '\0' && strcmp(s->hall, hall) != 0))
        {
            continue;
        }
        printColumn(s->name, 17);
        printColumn(s->matric, 13);
        printColumn(s->hall, 9);
        printColumn(e->destination, 15);
        printTime(e->returnBy);
        printStatus(e->status);
        printf("\n");
    }
    printf("\nStudents out: %d\n", countOut(r, hall));
    waitForEnter();
}

/* Lists the students who should be back already, with how late they are. */
void listOverdue(const Records *r)
{
    const Student *s;
    char late[24];
    int  i;

    printTitle("Overdue students");
    printf("Student          Matric no.   Hall     Was due back     Late by     Guardian\n");
    for (i = 0; i < r->exeatCount; i++)
    {
        if (r->exeats[i].status != ST_OVERDUE)
        {
            continue;
        }
        s = studentOf(r, &r->exeats[i]);
        formatHours(hoursLate(&r->exeats[i], timeNow()), late, sizeof late);
        printColumn(s->name, 17);
        printColumn(s->matric, 13);
        printColumn(s->hall, 9);
        printTime(r->exeats[i].returnBy);
        printColumn(late, 12);
        printf("%s\n", s->guardianPhone);
    }
    printf("\nOverdue: %d\n", countStatus(r, ST_OVERDUE));
    waitForEnter();
}

/* Prints every exeat of one student as a table, with the reason for a refusal. */
void listHistory(const Records *r, const char *matric)
{
    const Exeat *e;
    int total = 0;
    int i;

    printf("No.  Type      Destination    Leaves           Back by          Status\n");
    for (i = 0; i < r->exeatCount; i++)
    {
        e = &r->exeats[i];
        if (strcmp(e->matric, matric) != 0)
        {
            continue;
        }
        printf("%-5d", e->id);
        printColumn(typeName(e->type), 10);
        printColumn(e->destination, 15);
        printTime(e->leaveAt);
        printTime(e->returnBy);
        printStatus(e->status);
        printf("\n");
        if (e->status == ST_PENDING)
        {
            printf("     Waits for: %s\n", placeName(whoseTurn(r, e) == ROLE_WARDEN ? PL_HOSTEL : PL_AFFAIRS));
        }
        if (e->note[0] != '\0')
        {
            printf("     Note: %s\n", e->note);
        }
        total++;
    }
    printf("\nExeats: %d\n", total);
}

/* Shows every message to a guardian, oldest first. */
void listMessages(const Records *r)
{
    char when[20];
    int  i;

    printTitle("Messages to guardians");
    for (i = 0; i < r->noticeCount; i++)
    {
        formatDateTime(r->notices[i].when, when, sizeof when);
        printf("%s to %s\n", when, r->notices[i].phone);
        printWrapped(r->notices[i].text);
        printf("\n");
    }
    printf("Messages: %d. They are kept here. The website can send them by SMS or email.\n", r->noticeCount);
    waitForEnter();
}

/* Shows who went out and came in today. */
void listMoves(const Records *r)
{
    const Exeat *e;
    int total = 0;
    int i;

    printTitle("Movements today");
    printf("Student          Matric no.   Time out         Time in\n");
    for (i = 0; i < r->exeatCount; i++)
    {
        e = &r->exeats[i];
        if ((e->exitTime != 0 && sameDay(e->exitTime, timeNow())) ||
            (e->returnTime != 0 && sameDay(e->returnTime, timeNow())))
        {
            printColumn(studentOf(r, e)->name, 17);
            printColumn(e->matric, 13);
            printTime(e->exitTime);
            printTime(e->returnTime);
            printf("\n");
            total++;
        }
    }
    printf("\nStudents: %d\n", total);
    waitForEnter();
}

/* Lists every student with the holds. */
void listStudents(const Records *r)
{
    const Student *s;
    int i;

    printf("Matric no.   Student             Hall      Guardian        Phone        Holds\n");
    for (i = 0; i < r->studentCount; i++)
    {
        s = &r->students[i];
        printColumn(s->matric, 13);
        printColumn(s->name, 20);
        printColumn(s->hall, 10);
        printColumn(s->guardianName, 16);
        printColumn(s->guardianPhone, 13);
        printColour(C_RED, s->academicHold ? "Aca " : "");
        printColour(C_RED, s->disciplinaryHold ? "Dis" : "");
        printf("\n");
    }
    printf("\nStudents: %d. Aca is an academic hold, Dis is a disciplinary hold.\n", r->studentCount);
}

/* Lists every staff member. */
void listStaff(const Records *r)
{
    int i;

    printf("Staff ID   Name                    Job               Hall\n");
    for (i = 0; i < r->staffCount; i++)
    {
        printColumn(r->staff[i].id, 11);
        printColumn(r->staff[i].name, 24);
        printColumn(roleName(r->staff[i].role), 18);
        printf("%s\n", r->staff[i].hall);
    }
    printf("\nStaff: %d\n", r->staffCount);
}

/* Lists the periods when nobody may take a home exeat. */
void listClosed(const Records *r)
{
    int i;

    printf("No.  Name                    From             To\n");
    for (i = 0; i < r->closedCount; i++)
    {
        printf("%-5d", i + 1);
        printColumn(r->closed[i].name, 24);
        printTime(r->closed[i].from);
        printTime(r->closed[i].to);
        printf("\n");
    }
    printf("\nClosed periods: %d\n", r->closedCount);
}

/* Shows the totals for Student Affairs. */
void showReport(const Records *r)
{
    int status;

    printTitle("Report");
    printf("  Students registered    %4d\n", r->studentCount);
    printf("  Exeats on record       %4d\n\n", r->exeatCount);
    for (status = ST_PENDING; status <= ST_RETURNED_LATE; status++)
    {
        printf("    ");
        printColumn(statusName(status), 19);
        printf("%4d\n", countStatus(r, status));
    }
    printf("\n  Returned on time      %5.1f%%\n", onTimeRate(r));
}
