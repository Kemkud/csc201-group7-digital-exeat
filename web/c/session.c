/*
 * session.c
 * Remembers who is logged in, and stops people from guessing passwords.
 *
 * After a login the browser gets a long random text called a token, and shows it
 * again with every request. Only a hash of the token is saved here, so somebody
 * who reads the saved file cannot use it to log in.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "session.h"
#include "../../core/platform.h"
#include "../../lib/sha256.h"

#define MAX_SESSIONS   400
#define MAX_GUESSERS   100
#define WRONG_ALLOWED    5
#define WAIT_SECONDS   600          /* 10 minutes */

typedef struct {
    char   key[TOKEN_SIZE];         /* the hash of the token */
    char   id[16];                  /* who logged in         */
    time_t until;                   /* when it ends          */
} Session;

typedef struct {
    char   key[TOKEN_SIZE];         /* the hash of the ID and the network it came from */
    int    count;                   /* wrong passwords so far                          */
    time_t until;                   /* when they are forgotten                         */
} Guesser;

static Session sessions[MAX_SESSIONS];
static int     sessionCount;
static Guesser guessers[MAX_GUESSERS];
static int     guesserCount;
static char    text[MAX_SESSIONS * 110];

/* Turns two texts into one hash that cannot be turned back. */
static void hashText(const char *first, const char *second, char out[TOKEN_SIZE])
{
    SHA256_CTX sha;
    BYTE hash[32];
    int  i;

    sha256_init(&sha);
    sha256_update(&sha, (const BYTE *)first, strlen(first));
    sha256_update(&sha, (const BYTE *)" ", 1);
    sha256_update(&sha, (const BYTE *)second, strlen(second));
    sha256_final(&sha, hash);
    for (i = 0; i < 32; i++)
    {
        sprintf(out + i * 2, "%02x", hash[i]);
    }
}

static void saveSessions(void)
{
    int used = 0;
    int i;

    text[0] = '\0';
    for (i = 0; i < sessionCount; i++)
    {
        used += sprintf(text + used, "%s|%s|%.0f\n", sessions[i].key, sessions[i].id,
                        (double)sessions[i].until);
    }
    writeFile("sessions.txt", text);
}

static void saveGuessers(void)
{
    int used = 0;
    int i;

    text[0] = '\0';
    for (i = 0; i < guesserCount; i++)
    {
        used += sprintf(text + used, "%s|%d|%.0f\n", guessers[i].key, guessers[i].count,
                        (double)guessers[i].until);
    }
    writeFile("guesses.txt", text);
}

/* Reads both lists again after the website has been asleep. */
void loadSessions(void)
{
    char  *line;
    double until;

    sessionCount = 0;
    guesserCount = 0;
    if (readFile("sessions.txt", text, sizeof text) != -1)
    {
        for (line = strtok(text, "\n"); line != NULL && sessionCount < MAX_SESSIONS; line = strtok(NULL, "\n"))
        {
            if (sscanf(line, "%64[0-9a-f]|%15[^|]|%lf", sessions[sessionCount].key,
                       sessions[sessionCount].id, &until) == 3)
            {
                sessions[sessionCount].until = (time_t)until;
                sessionCount++;
            }
        }
    }
    if (readFile("guesses.txt", text, sizeof text) != -1)
    {
        for (line = strtok(text, "\n"); line != NULL && guesserCount < MAX_GUESSERS; line = strtok(NULL, "\n"))
        {
            if (sscanf(line, "%64[0-9a-f]|%d|%lf", guessers[guesserCount].key,
                       &guessers[guesserCount].count, &until) == 3)
            {
                guessers[guesserCount].until = (time_t)until;
                guesserCount++;
            }
        }
    }
}

/* Takes one session out of the list. The last one moves into its place. */
static void dropSession(int position)
{
    sessionCount--;
    sessions[position] = sessions[sessionCount];
}

/* ---- Logging in and out ---- */

/* Logs somebody in for a number of seconds. The browser must keep the token. */
void startSession(const char *id, long seconds, char token[TOKEN_SIZE], time_t now)
{
    unsigned char random[32];
    int oldest = 0;
    int i;

    for (i = sessionCount - 1; i >= 0; i--)
    {
        if (sessions[i].until <= now)
        {
            dropSession(i);                 /* already ended */
        }
    }
    if (sessionCount == MAX_SESSIONS)
    {
        for (i = 1; i < sessionCount; i++)
        {
            oldest = sessions[i].until < sessions[oldest].until ? i : oldest;
        }
        dropSession(oldest);
    }

    randomBytes(random, 32);
    for (i = 0; i < 32; i++)
    {
        sprintf(token + i * 2, "%02x", random[i]);
    }
    hashText(token, "", sessions[sessionCount].key);
    strcpy(sessions[sessionCount].id, id);
    sessions[sessionCount].until = now + seconds;
    sessionCount++;
    saveSessions();
}

/* Finds out who a token belongs to. Returns 1 and fills in id, or returns 0. */
int findSession(const char *token, char id[16], time_t now)
{
    char key[TOKEN_SIZE];
    int  i;

    if (strlen(token) != TOKEN_SIZE - 1)
    {
        return 0;
    }
    hashText(token, "", key);
    for (i = 0; i < sessionCount; i++)
    {
        if (strcmp(sessions[i].key, key) == 0 && sessions[i].until > now)
        {
            strcpy(id, sessions[i].id);
            return 1;
        }
    }
    return 0;
}

/* Logs one browser out. */
void endSession(const char *token)
{
    char key[TOKEN_SIZE];
    int  i;

    hashText(token, "", key);
    for (i = sessionCount - 1; i >= 0; i--)
    {
        if (strcmp(sessions[i].key, key) == 0)
        {
            dropSession(i);
        }
    }
    saveSessions();
}

/* Logs somebody out everywhere, for example after a new password. */
void endSessionsOf(const char *id)
{
    int i;

    for (i = sessionCount - 1; i >= 0; i--)
    {
        if (strcmp(sessions[i].id, id) == 0)
        {
            dropSession(i);
        }
    }
    saveSessions();
}

/* ---- Wrong passwords ---- */

/* Returns the place of a guesser in the list, or -1. Old ones are forgotten first. */
static int findGuesser(const char *id, const char *from, time_t now)
{
    char key[TOKEN_SIZE];
    int  found = -1;
    int  i;

    for (i = guesserCount - 1; i >= 0; i--)
    {
        if (guessers[i].until <= now)
        {
            guesserCount--;
            guessers[i] = guessers[guesserCount];
        }
    }
    hashText(id, from, key);
    for (i = 0; i < guesserCount; i++)
    {
        if (strcmp(guessers[i].key, key) == 0)
        {
            found = i;
        }
    }
    return found;
}

/* Returns 1 if there were too many wrong passwords for this ID from this network. */
int mustWait(const char *id, const char *from, time_t now)
{
    int i = findGuesser(id, from, now);

    return i != -1 && guessers[i].count >= WRONG_ALLOWED;
}

/* Counts one wrong password. After five, the next try has to wait. */
void countWrongPassword(const char *id, const char *from, time_t now)
{
    int i = findGuesser(id, from, now);

    if (i == -1)
    {
        if (guesserCount == MAX_GUESSERS)
        {
            guesserCount--;                 /* the last one makes room */
        }
        i = guesserCount;
        guesserCount++;
        hashText(id, from, guessers[i].key);
        guessers[i].count = 0;
    }
    guessers[i].count++;
    guessers[i].until = now + WAIT_SECONDS;
    saveGuessers();
}
