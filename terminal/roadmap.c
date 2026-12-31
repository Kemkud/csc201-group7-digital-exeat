/*
 * roadmap.c
 * Shows where students are: a list of everybody who is out, and the road map of one trip
 * with the time at every stop. A terminal has no map, so the road is drawn with letters.
 */
#include <stdio.h>
#include <string.h>
#include "roadmap.h"
#include "input.h"
#include "screen.h"
#include "../core/answers.h"
#include "../core/dates.h"
#include "../core/journey.h"
#include "../core/pretend.h"
#include "../core/records.h"
#include "../core/tracking.h"

/* Writes a time without the year, such as 08/01 18:00. */
static void shortTime(time_t t, char out[12])
{
    char full[20];

    formatDateTime(t, full, sizeof full);
    sprintf(out, "%.5s %.5s", full, full + 11);
}

/* Prints all towns in four columns. */
static void printTowns(void)
{
    int i;

    printf("\n");
    for (i = 0; i < countTowns(); i++)
    {
        printColumn(townAt(i)->name, 19);
        if (i % 4 == 3 || i == countTowns() - 1)
        {
            printf("\n");
        }
    }
    printf("\n");
}

/* Keeps asking until a town from the table is typed. */
void readTown(char town[24])
{
    const Town *found = NULL;

    while (found == NULL)
    {
        readRequired("Nearest town (or ? for the list): ", town, 24);
        found = findTown(town);
        if (strcmp(town, "?") == 0)
        {
            printTowns();
        }
        else if (found == NULL)
        {
            printf("%s\n", answerText(NO_TOWN));
        }
    }
    strcpy(town, found->name);
}

/* Prints one time of the road map. ~ is a guess, brackets mean that it is still to come. */
static void printStopTime(time_t t, int known, int width)
{
    char when[12];
    char text[24] = "-";

    shortTime(t, when);
    switch (known)
    {
        case KN_PASSED:   sprintf(text, "%s", when);    break;
        case KN_ABOUT:    sprintf(text, "~%s", when);   break;
        case KN_EXPECTED: sprintf(text, "(%s)", when);  break;
        case KN_LATEST:   sprintf(text, "by %s", when); break;
    }
    printColumn(text, width);
}

/* Prints the road with every stop, and the student at the right place between them. */
static void printRoadMap(const Exeat *e, const Trail *t, const Journey *j)
{
    const Stop *stop;
    StopTimes   times;
    char seen[12];
    int  shown = 0;
    int  i;

    shortTime(j->seen, seen);
    printf("  Going              Road                               Coming back\n\n");
    for (i = 0; i < j->road->stopCount; i++)
    {
        stop = &j->road->stops[i];
        if (!shown && t->count > 0 && j->km < stop->km)
        {
            printf("                     ");
            printColour(C_GREEN, "*  here");
            printf(", seen %s\n                     |\n", seen);
            shown = 1;
        }
        readStopTimes(e, t, j, i, &times);
        printf("  ");
        printStopTime(times.there, times.thereKnown, 19);
        printf("o  ");
        printColumn(stop->name, 23);
        printf("%4.0f km   ", stop->km);
        printStopTime(times.back, times.backKnown, 16);
        printf("\n");
        if (i < j->road->stopCount - 1)
        {
            printf("                     |\n");
        }
    }
    if (!shown && t->count > 0)
    {
        printf("                     ");
        printColour(C_GREEN, "*  here");
        printf(", seen %s\n", seen);
    }
    printf("\n  ~ is a guess, and a time in brackets is expected.\n");
    printf("  \"by\" is the latest time to pass a place and still be back in time.\n");
}

/* Prints a few lines about where one student is. */
static void printPlace(const Records *r, const Exeat *e, const Journey *j, const Trail *t)
{
    char   text[100], when[12];
    time_t since = timeNow() - j->seen;

    printf("No. %-4d %s, to %s\n", e->id, r->students[findStudent(r, e->matric)].name, e->town);
    describeStage(e, j, text, sizeof text);
    printf("         %s", text);
    if (j->stage != JN_THERE || j->away > OFF_ROAD_KM)
    {
        describePlace(e, t, j, text, sizeof text);
        printf(", %s", text);
    }
    formatHours((double)since / 3600, text, sizeof text);
    printf(". Seen %s%s.\n", since < 60 ? "just now" : text, since < 60 ? "" : " ago");
    if (j->arrives != 0)
    {
        shortTime(j->arrives, when);
        printf("         Should reach %s at %s.\n", j->stage == JN_GOING ? e->town : "the school", when);
    }
    if (j->tooLate)
    {
        printf("         ");
        printColour(C_RED, e->status == ST_OVERDUE ? "OVERDUE" : "CANNOT BE BACK IN TIME");
        printf("\n");
    }
    printf("\n");
}

/* Student Affairs: everybody who is out, and then the road map of one of them. */
void everybodyScreen(Records *r)
{
    const Exeat *e;
    Trail   t;
    Journey j;
    int     total = 0;
    int     i;

    movePretendStudents(r, timeNow());
    printTitle("Where everybody is");
    for (i = 0; i < r->exeatCount; i++)
    {
        e = &r->exeats[i];
        if (e->status == ST_OUT || e->status == ST_OVERDUE)
        {
            loadTrail(e->id, &t);
            if (readJourney(e, &t, timeNow(), &j))
            {
                printPlace(r, e, &j, &t);
                total++;
            }
        }
    }
    printf("Students on a trip: %d\n\n", total);
    i = findExeat(r, readInt("Exeat number for the road map, or 0 to go back: ", 0, 999999));
    if (i == -1)
    {
        return;
    }

    e = &r->exeats[i];
    printTitle(r->students[findStudent(r, e->matric)].name);
    loadTrail(e->id, &t);
    if (readJourney(e, &t, timeNow(), &j))
    {
        printRoadMap(e, &t, &j);
    }
    waitForEnter();
}

/* The student: the road map of the own trip, and a way to say "I am here". */
void myRoadScreen(Records *r, const Exeat *e, const Student *me)
{
    Trail   t;
    Journey j;
    int     before = r->noticeCount;
    int     choice;
    int     i;

    printTitle("My road map");
    if (e == NULL)
    {
        printf("You have no exeat. The road map appears when you have asked for one.\n");
        waitForEnter();
        return;
    }
    loadTrail(e->id, &t);
    if (!readJourney(e, &t, timeNow(), &j))
    {
        printf("This exeat has no road map.\n");
        waitForEnter();
        return;
    }
    printRoadMap(e, &t, &j);
    if (e->status != ST_OUT && e->status != ST_OVERDUE)
    {
        waitForEnter();
        return;
    }

    printf("\nYour guardian and Student Affairs can see where you are until you are back.\n\n");
    for (i = 0; i < j.road->stopCount; i++)
    {
        printf("  %2d. I am %s %s\n", i + 1, i == 0 ? "at" : "in", j.road->stops[i].name);
    }
    printf("   0. Go back\n\n");
    choice = readInt("Choose a number: ", 0, j.road->stopCount);
    if (choice != 0)
    {
        showResult(r, recordByHand(r, me, e->id, j.road->stops[choice - 1].name, timeNow()), "SAVED", before);
    }
}
