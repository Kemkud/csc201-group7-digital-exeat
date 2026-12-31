/*
 * student_menu.c
 * The student's screens: apply, see exeats, show the pass, ask for more time, cancel.
 */
#include <stdio.h>
#include <string.h>
#include "input.h"
#include "lists.h"
#include "menus.h"
#include "roadmap.h"
#include "screen.h"
#include "../core/answers.h"
#include "../core/dates.h"
#include "../core/requests.h"
#include "../core/rules.h"
#include "../core/status.h"

/* Finds the student's exeat that is not finished. Returns NULL if there is none. */
static const Exeat *findOpen(const Records *r, const Student *me)
{
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        if (strcmp(r->exeats[i].matric, me->matric) == 0 &&
            (r->exeats[i].status == ST_PENDING || isUsable(&r->exeats[i])))
        {
            return &r->exeats[i];
        }
    }
    return NULL;
}

/* Lets a student ask for an exeat. */
static void applyScreen(Records *r, const Student *me)
{
    char        home[80];
    const char *types[] = {
        "Day exeat         leave and come back on the same date",
        home,
        "Emergency exeat   for something that cannot wait"
    };
    Exeat wanted;
    int   before = r->noticeCount;
    int   answer;
    int   id;

    sprintf(home, "Home exeat        one night or more, with %d hours of notice", NOTICE_HOURS);
    memset(&wanted, 0, sizeof wanted);
    wanted.type = showMenu("Apply for an exeat", types, 3, "Go back");
    if (wanted.type == 0)
    {
        return;
    }

    /* Check the student's standing first, before any typing is wasted. */
    answer = checkStanding(r, me, wanted.type);
    if (answer != ALLOWED)
    {
        showResult(r, answer, "", r->noticeCount);
        return;
    }

    printf("\n");
    readRequired("Destination: ", wanted.destination, sizeof wanted.destination);
    readTown(wanted.town);
    readRequired("Reason:      ", wanted.reason, sizeof wanted.reason);
    printf("\nType dates like this: 08/01/2027 18:00\n");
    do
    {
        wanted.leaveAt = readDateTime("Leaving:     ");
        wanted.returnBy = readDateTime("Back by:     ");
        answer = checkEligibility(r, me, &wanted, timeNow());
        if (answer != ALLOWED)
        {
            printf("\n");
            printColour(C_RED, "NOT ALLOWED");
            printf("\n%s\n\n", answerText(answer));
        }
    } while (answer != ALLOWED && askYesNo("Try other dates? (Y/N): ") == 'Y');

    if (answer != ALLOWED || askYesNo("\nSend this request? (Y/N): ") == 'N')
    {
        printf("\nNothing was sent.\n");
        waitForEnter();
        return;
    }
    showResult(r, applyForExeat(r, me, &wanted, timeNow(), &id), "REQUEST SENT", before);
}

/* Shows the pass with its PIN and QR code, if the student has one. */
static void passScreen(const Records *r, const Student *me)
{
    const Exeat *e = findOpen(r, me);

    printTitle("My pass");
    if (e == NULL || e->status == ST_PENDING)
    {
        printf("You have no pass. It appears here when the hostel and Student Affairs have approved\n"
               "your request.\n");
        if (e != NULL)
        {
            printf("\n");
            printExeat(r, e);
        }
        waitForEnter();
        return;
    }
    printExeat(r, e);
    printf("  %-17s", "PIN");
    printColour(C_BOLD, e->pin);
    printf("\n\nShow this PIN or QR code at the gate, together with your ID card.\n\n");
    printQr(e->pin);
    waitForEnter();
}

/* Asks for a later return time while the student is out. */
static void moreTimeScreen(Records *r, const Student *me)
{
    const Exeat *e = findOpen(r, me);
    char   why[100];
    time_t until;

    printTitle("Ask for more time");
    if (e == NULL || (e->status != ST_OUT && e->status != ST_OVERDUE))
    {
        showResult(r, NOT_OUT, "", r->noticeCount);
        return;
    }
    printExeat(r, e);
    printf("\n");
    until = readDateTime("New return time: ");
    readRequired("Why?             ", why, sizeof why);
    showResult(r, askForMoreTime(r, me, e->id, until, why, timeNow()), "REQUEST SENT", r->noticeCount);
}

/* Cancels the student's request or unused pass. */
static void cancelScreen(Records *r, const Student *me)
{
    const Exeat *e = findOpen(r, me);
    int before = r->noticeCount;

    printTitle("Cancel a request");
    if (e == NULL || (e->status != ST_PENDING && e->status != ST_APPROVED))
    {
        showResult(r, NOTHING_TO_CANCEL, "", before);
        return;
    }
    printExeat(r, e);
    if (askYesNo("\nCancel this exeat? (Y/N): ") == 'N')
    {
        printf("\nNothing was changed.\n");
        waitForEnter();
        return;
    }
    showResult(r, cancelExeat(r, me, e->id, timeNow()), "CANCELLED", before);
}

/* The menu for a student. */
void studentMenu(Records *r, int position)
{
    const Student *me = &r->students[position];
    const char *options[] = {
        "Apply for an exeat", "My exeats", "My pass (PIN and QR code)", "My road map, and where I am",
        "Ask for more time", "Cancel a request", "Change my password"
    };
    char title[120];
    int  choice;

    sprintf(title, "Student: %s, %s", me->name, me->matric);
    do
    {
        updateStatuses(r, timeNow());
        choice = showMenu(title, options, 7, "Log out");
        switch (choice)
        {
            case 1: applyScreen(r, me);    break;
            case 2:
                printTitle("My exeats");
                listHistory(r, me->matric);
                waitForEnter();
                break;
            case 3: passScreen(r, me);     break;
            case 4: myRoadScreen(r, findOpen(r, me), me); break;
            case 5: moreTimeScreen(r, me); break;
            case 6: cancelScreen(r, me);   break;
            case 7: newPassword(r, ROLE_STUDENT, position); break;
        }
    } while (choice != 0);
}
