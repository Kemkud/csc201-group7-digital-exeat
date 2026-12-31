/*
 * security_menu.c
 * The screens at the main gate, which agrees last: check a PIN, compare the ID card,
 * then approve the exit or record the return.
 */
#include <stdio.h>
#include <string.h>
#include "input.h"
#include "lists.h"
#include "menus.h"
#include "screen.h"
#include "../core/answers.h"
#include "../core/dates.h"
#include "../core/gate.h"
#include "../core/rules.h"
#include "../core/status.h"

/* Shows a pass, asks for the ID card, then approves the exit or records the return. */
static void checkCard(Records *r, const Staff *me, int position)
{
    const Exeat *e = &r->exeats[position];
    char   late[24];
    time_t now = timeNow();
    int    before = r->noticeCount;
    int    answer;

    printf("\n");
    printExeat(r, e);
    if (checkPass(e, now) != ALLOWED)
    {
        showResult(r, checkPass(e, now), "", before);
        return;
    }

    /* A PIN can be shared with a friend, so the ID card decides. */
    if (askYesNo("\nDoes the ID card match this student? (Y/N): ") == 'N')
    {
        printf("\n");
        printColour(C_RED, "REFUSED");
        printf("\nNothing was recorded. Ask Student Affairs who this is.\n");
        waitForEnter();
        return;
    }

    if (e->status == ST_APPROVED)
    {
        showResult(r, letOut(r, e->id, me, now), "EXIT APPROVED", before);
        return;
    }
    answer = letIn(r, e->id, me, now);
    if (answer == ALLOWED && e->status == ST_RETURNED_LATE)
    {
        formatHours(hoursLate(e, now), late, sizeof late);
        printf("\n");
        printColour(C_RED, "LATE");
        printf(" by %s. The student is on hold until Student Affairs clears it.\n", late);
    }
    showResult(r, answer, "RETURN RECORDED", before);
}

/* The gate screen. It keeps asking for PINs until security types 0. */
static void pinScreen(Records *r, const Staff *me)
{
    char pin[16];
    int  position;

    while (1)
    {
        printTitle("Gate check");
        readRequired("Enter or scan the PIN, or 0 to go back: ", pin, sizeof pin);
        if (strcmp(pin, "0") == 0)
        {
            return;
        }
        updateStatuses(r, timeNow());
        position = findByPin(r, pin);
        if (position == -1)
        {
            showResult(r, NOT_USABLE, "", r->noticeCount);
        }
        else
        {
            checkCard(r, me, position);
        }
    }
}

/* For a lost PIN: finds the pass with the matric number instead. */
static void matricScreen(Records *r, const Staff *me)
{
    char matric[16];
    int  position;

    printTitle("Find a pass by matric number");
    readId("Matric number: ", matric, sizeof matric);
    position = findByMatric(r, matric);
    if (position == -1)
    {
        showResult(r, whyNoPass(r, matric), "", r->noticeCount);
    }
    else
    {
        checkCard(r, me, position);
    }
}

/* The menu for security at the main gate. */
void securityMenu(Records *r, int position)
{
    const Staff *me = &r->staff[position];
    const char  *options[] = {
        "Check a PIN", "Find a pass by matric number (lost PIN)", "Who is out now",
        "Movements today", "Change my password"
    };
    char title[120];
    int  choice;

    sprintf(title, "Security: %s", me->name);
    do
    {
        updateStatuses(r, timeNow());
        choice = showMenu(title, options, 5, "Log out");
        switch (choice)
        {
            case 1: pinScreen(r, me);                        break;
            case 2: matricScreen(r, me);                     break;
            case 3: listOut(r, "");                          break;
            case 4: listMoves(r);                            break;
            case 5: newPassword(r, ROLE_SECURITY, position); break;
        }
    } while (choice != 0);
}
