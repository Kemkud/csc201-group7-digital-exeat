/*
 * platform.h
 * Four things that work differently on a computer and on the internet.
 *
 * They are declared once here and defined twice:
 *   terminal/platform.c   saves files in the data folder of this computer
 *   web/c/platform.c      saves files in the website's own storage
 * Every other file calls them without knowing which version is running.
 */
#ifndef PLATFORM_H
#define PLATFORM_H

/* Reads a whole file into out. Returns its length, or -1 if there is no such file. */
int  readFile(const char *name, char *out, int size);

/* Replaces a whole file. Returns 1 if it was saved, or 0 if it was not. */
int  writeFile(const char *name, const char *text);

/* Deletes a file. Nothing happens if there is no such file. */
void deleteFile(const char *name);

/* Fills out with random bytes that nobody can predict. */
void randomBytes(unsigned char *out, int count);

#endif
