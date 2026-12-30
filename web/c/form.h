/*
 * form.h
 * Declares the functions that read what a web page sent.
 */
#ifndef FORM_H
#define FORM_H

#include <time.h>

void   setForm(const char *text);
int    getRaw(const char *name, char *out, int size);
void   getField(const char *name, char *out, int size);
void   getId(const char *name, char *out, int size);
int    getNumber(const char *name);
time_t getTime(const char *name);

#endif
