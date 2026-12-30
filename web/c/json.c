/*
 * json.c
 * Writes an answer in JSON, the format that web pages understand. For example
 *     {"ok":true,"message":"Request sent.","id":12}
 * Every value has a name. Inside a list, between [ and ], the name is NULL.
 */
#include <stdio.h>
#include <string.h>
#include "json.h"

static char *out;                   /* where the answer is written       */
static int   size;                  /* how much room there is            */
static int   used;                  /* how much of it is filled          */
static int   needsComma;            /* 1 if a value was just written     */

/* Starts a new answer. */
void jsonStart(char *buffer, int bufferSize)
{
    out = buffer;
    size = bufferSize;
    used = 0;
    needsComma = 0;
    out[0] = '\0';
}

/* Lends the empty buffer to a function that writes something else, such as a file. */
char *jsonPlace(int *room)
{
    *room = size;
    return out;
}

/* Returns 1 if the whole answer fitted, or 0 if it was too long. */
int jsonFits(void)
{
    return used < size - 1;
}

/* Adds one letter. Letters that do not fit are dropped, never written outside. */
static void addLetter(char c)
{
    if (used < size - 1)
    {
        out[used] = c;
        used++;
        out[used] = '\0';
    }
}

/* Adds a text exactly as it is. */
void jsonPlain(const char *text)
{
    while (*text != '\0')
    {
        addLetter(*text);
        text++;
    }
}

/* Adds a text between quotation marks. Signs with a special meaning get a \ first. */
static void addQuoted(const char *text)
{
    char code[8];

    addLetter('"');
    while (*text != '\0')
    {
        if (*text == '"' || *text == '\\')
        {
            addLetter('\\');
            addLetter(*text);
        }
        else if ((unsigned char)*text < 32)
        {
            sprintf(code, "\\u%04x", (unsigned int)(unsigned char)*text);
            jsonPlain(code);
        }
        else
        {
            addLetter(*text);
        }
        text++;
    }
    addLetter('"');
}

/* Starts a value: the comma after the one before, and then the name. */
static void startValue(const char *name)
{
    if (needsComma)
    {
        addLetter(',');
    }
    if (name != NULL)
    {
        addQuoted(name);
        addLetter(':');
    }
    needsComma = 1;
}

/* Opens a group with { or a list with [ */
void jsonOpen(const char *name, char bracket)
{
    startValue(name);
    addLetter(bracket);
    needsComma = 0;
}

/* Closes a group with } or a list with ] */
void jsonClose(char bracket)
{
    addLetter(bracket);
    needsComma = 1;
}

void jsonText(const char *name, const char *value)
{
    startValue(name);
    addQuoted(value);
}

void jsonNumber(const char *name, double value)
{
    char number[32];

    startValue(name);
    sprintf(number, "%.12g", value);
    jsonPlain(number);
}

void jsonYesNo(const char *name, int value)
{
    startValue(name);
    jsonPlain(value ? "true" : "false");
}
