/*
 * input.h
 * Declares the functions that read and check what the user types.
 */
#ifndef INPUT_H
#define INPUT_H

#include <time.h>

void   readLine(const char *question, char *out, int size);
void   readRequired(const char *question, char *out, int size);
void   readId(const char *question, char *out, int size);
void   readPassword(const char *question, char *out, int size);
int    readInt(const char *question, int min, int max);
char   askYesNo(const char *question);
time_t readDateTime(const char *question);

#endif
