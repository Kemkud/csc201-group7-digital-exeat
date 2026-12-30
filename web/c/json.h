/*
 * json.h
 * Declares the functions that write an answer for a web page.
 */
#ifndef JSON_H
#define JSON_H

void jsonStart(char *buffer, int bufferSize);
void jsonOpen(const char *name, char bracket);
void jsonClose(char bracket);
void jsonText(const char *name, const char *value);
void jsonNumber(const char *name, double value);
void jsonYesNo(const char *name, int value);
void jsonPlain(const char *text);
char *jsonPlace(int *room);
int  jsonFits(void);

#endif
