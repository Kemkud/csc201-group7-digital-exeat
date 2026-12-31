/*
 * affairs_menu.c
 * The screens of Student Affairs: students, staff, closed dates and the report.
 */
#include <stdio.h>
#include <string.h>
#include "input.h"
#include "lists.h"
#include "menus.h"
#include "roadmap.h"
#include "screen.h"
#include "../core/answers.h"
#include "../core/approval.h"
#include "../core/auth.h"
#include "../core/dates.h"
#include "../core/platform.h"
#include "../core/records.h"
#include "../core/reports.h"
#include "../core/status.h"

/* Asks for a matric number. Returns the student's position, or -1 if unknown. */
static int askForStudent(const Records *r)
{
    char matric[16];
    int  i;

    readId("Matric number: ", matric, sizeof matric);
    i = findStudent(r, matric);
    if (i == -1)
    {
        showResult(r, NOT_FOUND, "", r->noticeCount);
    }
    return i;
}

/* Reads the guardian's details into a student's record. */
static void readGuardian(Student *s)
{
    readRequired("Guardian's name:  ", s->guardianName, sizeof s->guardianName);
    readRequired("Guardian's phone: ", s->guardianPhone, sizeof s->guardianPhone);
    readLine("Guardian's email (or just press Enter): ", s->guardianEmail, sizeof s->guardianEmail);
}

/* Registers a student. */
static void addStudentScreen(Records *r)
{
    Student s;
    char    password[LONGEST_PASSWORD + 2];

    printTitle("Add a student");
    memset(&s, 0, sizeof s);
    readId("Matric number:    ", s.matric, sizeof s.matric);
    readRequired("Full name:        ", s.name, sizeof s.name);
    readRequired("Hall:             ", s.hall, sizeof s.hall);
    readGuardian(&s);
    readPassword("First password (at least 8 characters): ", password, sizeof password);
    showResult(r, addStudent(r, &s, password), "STUDENT ADDED", r->noticeCount);
}

/* Changes the guardian, places or clears a hold, or removes a student. */
static void changeStudentScreen(Records *r)
{
    char        academic[40], disciplinary[40], title[120];
    const char *options[] = { "Change the guardian", academic, disciplinary, "Remove this student" };
    Student     s;
    int         i;

    printTitle("Change a student");
    i = askForStudent(r);
    if (i == -1)
    {
        return;
    }

    s = r->students[i];                     /* a copy, so nothing changes until it is saved */
    sprintf(title, "%s, %s, %s", s.name, s.matric, s.hall);
    sprintf(academic, "%s the academic hold", s.academicHold ? "Clear" : "Place");
    sprintf(disciplinary, "%s the disciplinary hold", s.disciplinaryHold ? "Clear" : "Place");
    switch (showMenu(title, options, 4, "Go back"))
    {
        case 1:
            printf("\nGuardian now: %s, %s\n\n", s.guardianName, s.guardianPhone);
            readGuardian(&s);
            showResult(r, editStudent(r, &s), "GUARDIAN CHANGED", r->noticeCount);
            break;

        case 2:
            showResult(r, setHold(r, s.matric, !s.academicHold, s.disciplinaryHold),
                       s.academicHold ? "HOLD CLEARED" : "HOLD PLACED", r->noticeCount);
            break;

        case 3:
            showResult(r, setHold(r, s.matric, s.academicHold, !s.disciplinaryHold),
                       s.disciplinaryHold ? "HOLD CLEARED" : "HOLD PLACED", r->noticeCount);
            break;

        case 4:
            if (askYesNo("\nThe old exeats are deleted too. Remove this student? (Y/N): ") == 'Y')
            {
                showResult(r, removeStudent(r, s.matric), "STUDENT REMOVED", r->noticeCount);
            }
            break;
    }
}

/* Everything about students in one screen. */
static void studentsScreen(Records *r)
{
    int choice;

    printTitle("Students");
    listStudents(r);
    printf("\n   1. Add a student\n   2. Change a student\n   3. See a student's exeats\n   0. Go back\n\n");
    choice = readInt("Choose a number: ", 0, 3);
    if (choice == 1)
    {
        addStudentScreen(r);
    }
    else if (choice == 2)
    {
        changeStudentScreen(r);
    }
    else if (choice == 3)
    {
        choice = askForStudent(r);
        if (choice != -1)
        {
            printTitle(r->students[choice].name);
            listHistory(r, r->students[choice].matric);
            waitForEnter();
        }
    }
}

/* Registers a staff member. */
static void addStaffScreen(Records *r)
{
    const int roles[] = { ROLE_WARDEN, ROLE_AFFAIRS, ROLE_SECURITY };
    Staff who;
    char  password[LONGEST_PASSWORD + 2];

    printTitle("Add a staff member");
    memset(&who, 0, sizeof who);
    readId("Staff ID:  ", who.id, sizeof who.id);
    readRequired("Full name: ", who.name, sizeof who.name);
    printf("\n   1. Hostel management (hall warden)\n   2. Student Affairs\n   3. Security\n\n");
    who.role = roles[readInt("Choose a job: ", 1, 3) - 1];
    if (who.role == ROLE_WARDEN)
    {
        readRequired("Which hall? ", who.hall, sizeof who.hall);
    }
    readPassword("First password (at least 8 characters): ", password, sizeof password);
    showResult(r, addStaff(r, &who, password), "STAFF MEMBER ADDED", r->noticeCount);
}

/* Everything about staff in one screen. me: the person who is using it. */
static void staffScreen(Records *r, const char *me)
{
    char id[16];
    int  choice;

    printTitle("Staff");
    listStaff(r);
    printf("\n   1. Add a staff member\n   2. Remove a staff member\n   0. Go back\n\n");
    choice = readInt("Choose a number: ", 0, 2);
    if (choice == 1)
    {
        addStaffScreen(r);
    }
    else if (choice == 2)
    {
        readId("Staff ID: ", id, sizeof id);
        if (strcmp(id, me) == 0)
        {
            printf("\nYou cannot remove yourself.\n");
            waitForEnter();
            return;
        }
        showResult(r, removeStaff(r, id), "STAFF MEMBER REMOVED", r->noticeCount);
    }
}

/* Everything about closed dates in one screen. */
static void closedScreen(Records *r)
{
    ClosedDate dates;
    int        choice;

    printTitle("Dates when nobody may take a home exeat");
    listClosed(r);
    printf("\n   1. Add closed dates\n   2. Remove closed dates\n   0. Go back\n\n");
    choice = readInt("Choose a number: ", 0, 2);
    if (choice == 1)
    {
        memset(&dates, 0, sizeof dates);
        readRequired("Name, such as Exam weeks: ", dates.name, sizeof dates.name);
        dates.from = readDateTime("From (such as 18/01/2027 00:00): ");
        dates.to = readDateTime("To   (such as 29/01/2027 23:59): ");
        showResult(r, addClosed(r, &dates), "CLOSED DATES ADDED", r->noticeCount);
    }
    else if (choice == 2)
    {
        showResult(r, removeClosed(r, readInt("Which number? ", 1, MAX_CLOSED) - 1),
                   "CLOSED DATES REMOVED", r->noticeCount);
    }
}

/* Gives somebody a new password, for a user who has forgotten the old one. */
static void forgottenScreen(Records *r)
{
    char id[16];
    char password[LONGEST_PASSWORD + 2];

    printTitle("Somebody has forgotten a password");
    readId("Matric number or staff ID: ", id, sizeof id);
    readPassword("New password (at least 8 characters): ", password, sizeof password);
    showResult(r, setPassword(r, id, password), "NEW PASSWORD SAVED", r->noticeCount);
}

/* Shows the report, and saves it for Excel if it is wanted. */
static void reportScreen(const Records *r)
{
    static char csv[1800000];

    showReport(r);
    if (askYesNo("\nSave all exeats as a file for Excel? (Y/N): ") == 'Y')
    {
        if (writeCsv(r, csv, sizeof csv) > 0 && writeFile("report.csv", csv))
        {
            printf("\nSaved. Open report.csv in the data folder.\n");
        }
        else
        {
            printf("\nThe file could not be saved.\n");
        }
        waitForEnter();
    }
}

/* The menu for Student Affairs. */
void affairsMenu(Records *r, int position)
{
    char        id[16];
    char        waiting[60];
    char        overdue[60];
    const char *options[] = {
        waiting, overdue, "Who is out now", "Where everybody is", "Students", "Staff", "Closed dates", "Report",
        "Messages to guardians", "Somebody forgot a password", "Change my password"
    };
    char        title[120];
    int         choice;

    strcpy(id, r->staff[position].id);
    sprintf(title, "Student Affairs: %s", r->staff[position].name);
    do
    {
        updateStatuses(r, timeNow());
        position = findStaff(r, id);        /* the list may have moved */
        sprintf(waiting, "Requests waiting for me (%d)", countPending(r, &r->staff[position]));
        sprintf(overdue, "Overdue students (%d)", countStatus(r, ST_OVERDUE));
        choice = showMenu(title, options, 11, "Log out");
        switch (choice)
        {
            case 1:  reviewRequests(r, &r->staff[position]);   break;
            case 2:  listOverdue(r);                           break;
            case 3:  listOut(r, "");                           break;
            case 4:  everybodyScreen(r);                       break;
            case 5:  studentsScreen(r);                        break;
            case 6:  staffScreen(r, id);                       break;
            case 7:  closedScreen(r);                          break;
            case 8:  reportScreen(r);                          break;
            case 9:  listMessages(r);                          break;
            case 10: forgottenScreen(r);                       break;
            case 11: newPassword(r, ROLE_AFFAIRS, position);   break;
        }
    } while (choice != 0);
}
