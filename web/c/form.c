/*
 * form.c
 * Reads what a web page sent. It arrives as one long text, for example
 *     action=apply&type=Day&destination=Osogbo+town
 * A space is written as + and other signs as % with two letters.
 */
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "form.h"
#include "../../core/dates.h"
#include "../../core/text.h"

static const char *sent = "";       /* what the page sent this time */

/* Remembers the text, so the other functions can look inside it. */
void setForm(const char *text)
{
    sent = text;
}

/* Returns the value of one of the letters after a %, or -1 if it is not one. */
static int hexValue(char c)
{
    if (isdigit((unsigned char)c))
    {
        return c - '0';
    }
    c = (char)tolower((unsigned char)c);
    return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

/*
 * Copies one field exactly as it was typed. Passwords need this.
 * Returns 1 if the page sent this field, or 0 if it did not.
 */
int getRaw(const char *name, char *out, int size)
{
    const char *place = sent;
    int length = (int)strlen(name);
    int used = 0;

    /* Find the place where name= starts. */
    while (strncmp(place, name, (size_t)length) != 0 || place[length] != '=')
    {
        place = strchr(place, '&');
        if (place == NULL)
        {
            out[0] = '\0';
            return 0;
        }
        place++;
    }
    place += length + 1;

    while (*place != '\0' && *place != '&' && used < size - 1)
    {
        if (*place == '%' && hexValue(place[1]) != -1 && hexValue(place[2]) != -1)
        {
            out[used] = (char)(hexValue(place[1]) * 16 + hexValue(place[2]));
            place += 3;
        }
        else
        {
            out[used] = *place == '+' ? ' ' : *place;
            place++;
        }
        used++;
    }
    out[used] = '\0';
    return 1;
}

/* Copies one field and cleans it, so it is safe to save. */
void getField(const char *name, char *out, int size)
{
    char typed[600];

    getRaw(name, typed, sizeof typed);
    copyText(out, size, typed);
}

/* Copies a matric number or staff ID in capital letters. */
void getId(const char *name, char *out, int size)
{
    getField(name, out, size);
    toUpperText(out);
}

/* Returns a field as a whole number, or 0 if it is not one. */
int getNumber(const char *name)
{
    char typed[16];

    getField(name, typed, sizeof typed);
    return atoi(typed);
}

/* Returns a field such as 08/01/2027 18:00 as a time, or 0 if it is not a real one. */
time_t getTime(const char *name)
{
    char   typed[24];
    time_t t = 0;

    getField(name, typed, sizeof typed);
    parseDateTime(typed, &t);
    return t;
}
