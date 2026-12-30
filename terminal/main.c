/*
 * main.c
 * Digital Exeat System, terminal version
 *
 * Starts the program, logs a user in and opens the right menu. The rules are in the
 * core folder, and the website uses the very same files.
 */
#include <stdio.h>
#include "folder.h"
#include "input.h"
#include "menus.h"
#include "screen.h"
#include "../core/answers.h"
#include "../core/auth.h"
#include "../core/dates.h"
#include "../core/sample.h"
#include "../core/status.h"
#include "../core/storage.h"

#define LOGIN_TRIES 3

/* Shows the login screen. Returns the role, or ROLE_NONE after too many tries. */
static int logIn(const Records *r, int *position)
{
    char id[16];
    char password[LONGEST_PASSWORD + 2];
    int  tries;
    int  role;

    printTitle("Log in");
    printf("Students use their matric number. Staff use their staff ID.\n\n");

    for (tries = LOGIN_TRIES; tries > 0; tries--)
    {
        readId("ID: ", id, sizeof id);
        readPassword("Password (hidden while you type): ", password, sizeof password);

        role = checkLogin(r, id, password, position);
        if (role != ROLE_NONE)
        {
            return role;
        }
        printColour(C_RED, answerText(WRONG_LOGIN));
        printf(" Tries left: %d\n\n", tries - 1);
    }
    waitForEnter();
    return ROLE_NONE;
}

/* Lets any user choose a new password. Every menu has it. */
void newPassword(Records *r, int role, int position)
{
    char old[LONGEST_PASSWORD + 2];
    char fresh[LONGEST_PASSWORD + 2];
    char again[LONGEST_PASSWORD + 2];
    int  i = 0;

    printTitle("Change my password");
    readPassword("Old password: ", old, sizeof old);
    readPassword("New password (at least 8 characters): ", fresh, sizeof fresh);
    readPassword("New password again: ", again, sizeof again);
    while (fresh[i] != '\0' && fresh[i] == again[i])
    {
        i++;
    }
    if (fresh[i] != again[i])
    {
        printf("\nThe two new passwords are not the same. Nothing was changed.\n");
        waitForEnter();
        return;
    }
    showResult(r, changePassword(r, role, position, old, fresh), "PASSWORD CHANGED", r->noticeCount);
}

/* Loads the records. The first time, it fills the program with made-up people. */
static int openRecords(Records *r)
{
    int found = loadAll(r);

    if (!folderWorks())
    {
        printf("The program cannot save files in the data folder.\n"
               "Start it from the main folder of the project, where the data folder is.\n");
        return 0;
    }
    if (found == -1)
    {
        printf("One of the files in the data folder is damaged. Delete all the files in it\n"
               "to start again with the made-up people.\n");
        return 0;
    }
    if (found == 0)
    {
        loadSample(r, timeNow());
        saveAll(r);
        printf("The program starts with made-up people. Their password is %s\n", SAMPLE_PASSWORD);
        waitForEnter();
    }
    return 1;
}

int main(void)
{
    static Records records;         /* static, because it is too big for the stack */
    const char *options[] = { "Log in" };
    int position = 0;
    int choice;

    prepareScreen();
    if (!openRecords(&records))
    {
        waitForEnter();
        return 1;
    }

    do
    {
        updateStatuses(&records, timeNow());
        choice = showMenu("Welcome", options, 1, "Exit");
        if (choice == 1)
        {
            switch (logIn(&records, &position))
            {
                case ROLE_STUDENT:  studentMenu(&records, position);  break;
                case ROLE_WARDEN:   wardenMenu(&records, position);   break;
                case ROLE_AFFAIRS:  affairsMenu(&records, position);  break;
                case ROLE_SECURITY: securityMenu(&records, position); break;
            }
        }
    } while (choice != 0);

    printf("Goodbye.\n");
    return 0;
}
