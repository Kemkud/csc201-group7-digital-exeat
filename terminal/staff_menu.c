/*
 * staff_menu.c
 * The screens where the hostel and Student Affairs decide on requests, and the menu of
 * the hall warden, who is the hostel management.
 */
#include <stdio.h>
#include <string.h>
#include "input.h"
#include "lists.h"
#include "menus.h"
#include "screen.h"
#include "../core/answers.h"
#include "../core/approval.h"
#include "../core/dates.h"
#include "../core/records.h"
#include "../core/status.h"

/* Prints what staff need to know about the student before they decide. */
static void printStudent(const Student *s)
{
    char guardian[80];

    snprintf(guardian, sizeof guardian, "%s, %s", s->guardianName, s->guardianPhone);
    printLine("Guardian", guardian);
    printf("  %-17s", "Standing");
    if (!s->academicHold && !s->disciplinaryHold)
    {
        printColour(C_GREEN, "Clear");
    }
    if (s->academicHold)
    {
        printColour(C_RED, "Academic hold  ");
    }
    if (s->disciplinaryHold)
    {
        printColour(C_RED, "Disciplinary hold");
    }
    printf("\n");
}

/* Goes through the students who asked for more time, one by one. */
static void reviewMoreTime(Records *r, const Staff *who)
{
    Exeat *e;
    char   until[20];
    int    before;
    int    choice;
    int    i;

    for (i = 0; i < r->exeatCount; i++)
    {
        e = &r->exeats[i];
        if (!canGiveTime(e, who))
        {
            continue;
        }
        printTitle("A student asks for more time");
        printExeat(r, e);
        formatDateTime(e->moreTime, until, sizeof until);
        printLine("Asks for", until);
        printLine("Because", e->moreWhy);
        printf("\n   1. Approve\n   2. Refuse\n   0. Decide later\n\n");
        choice = readInt("Choose a number: ", 0, 2);
        if (choice != 0)
        {
            before = r->noticeCount;
            showResult(r, decideMoreTime(r, e->id, who, choice == 1, timeNow()),
                       choice == 1 ? "MORE TIME APPROVED" : "MORE TIME REFUSED", before);
        }
    }
}

/* Shows one request and asks for a decision. */
static void decideOne(Records *r, const Staff *who, const Exeat *e)
{
    char why[100];
    int  before = r->noticeCount;
    int  choice;

    printTitle("Decide on a request");
    printExeat(r, e);
    printLine("Reason", e->reason);
    printStudent(&r->students[findStudent(r, e->matric)]);
    printf("\n   1. Approve\n   2. Refuse\n   0. Go back\n\n");
    choice = readInt("Choose a number: ", 0, 2);

    if (choice == 1)
    {
        showResult(r, approveExeat(r, e->id, who, timeNow()),
                   who->role == ROLE_WARDEN ? "APPROVED. STUDENT AFFAIRS IS NEXT." : "APPROVED", before);
    }
    else if (choice == 2)
    {
        readRequired("Reason for refusing: ", why, sizeof why);
        showResult(r, refuseExeat(r, e->id, who, why, timeNow()), "REFUSED", before);
    }
}

/* The screen where staff open a request and approve or refuse it. */
void reviewRequests(Records *r, const Staff *who)
{
    int waiting = 1;
    int number;
    int i;

    reviewMoreTime(r, who);
    while (waiting > 0)
    {
        waiting = 0;
        for (i = 0; i < r->exeatCount; i++)
        {
            waiting += canDecide(r, &r->exeats[i], who);
        }
        printTitle("Requests waiting for you");
        if (waiting == 0)
        {
            printf("Nothing is waiting for you.\n");
            waitForEnter();
            return;
        }

        listPending(r, who);
        number = readInt("\nEnter a request number, or 0 to go back: ", 0, 999999);
        if (number == 0)
        {
            return;
        }
        i = findExeat(r, number);
        if (i == -1 || !canDecide(r, &r->exeats[i], who))
        {
            printf("That number is not in the list.\n");
            waitForEnter();
        }
        else
        {
            decideOne(r, who, &r->exeats[i]);
        }
    }
}

/* The menu for a hall warden, who is the hostel management. */
void wardenMenu(Records *r, int position)
{
    const Staff *me = &r->staff[position];
    char         waiting[60];
    const char  *options[] = { waiting, "Who is out from my hall", "Change my password" };
    char         title[120];
    int          choice;

    sprintf(title, "Hostel management: %s, %s", me->name, me->hall);
    do
    {
        updateStatuses(r, timeNow());
        sprintf(waiting, "Requests waiting for me (%d)", countPending(r, me));
        choice = showMenu(title, options, 3, "Log out");
        switch (choice)
        {
            case 1: reviewRequests(r, me);                 break;
            case 2: listOut(r, me->hall);                  break;
            case 3: newPassword(r, ROLE_WARDEN, position); break;
        }
    } while (choice != 0);
}
