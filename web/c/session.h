/*
 * session.h
 * Declares the functions that remember who is logged in.
 */
#ifndef SESSION_H
#define SESSION_H

#include <time.h>

#define TOKEN_SIZE 65

void loadSessions(void);
void startSession(const char *id, long seconds, char token[TOKEN_SIZE], time_t now);
int  findSession(const char *token, char id[16], time_t now);
void endSession(const char *token);
void endSessionsOf(const char *id);

int  mustWait(const char *id, const char *from, time_t now);
void countWrongPassword(const char *id, const char *from, time_t now);

#endif
