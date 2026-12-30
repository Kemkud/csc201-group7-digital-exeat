/*
 * dates.c
 * Everything about dates and times. Nigeria is one hour ahead of UTC all year,
 * so the program works that out itself. It gives the same answer on any
 * computer, even one whose clock is set to another country.
 */
#include <stdio.h>
#include <string.h>
#include "dates.h"

#define SCHOOL_OFFSET 3600          /* one hour, in seconds */
#define ONE_DAY       86400

static long clockAhead = 0;         /* 0 is the real time */

/* Moves the program's clock forward. Only the website's practice copies do this. */
void setClockAhead(long seconds)
{
    clockAhead = seconds;
}

/* Returns the time now, without seconds, so 18:00:40 still counts as 18:00. */
time_t timeNow(void)
{
    time_t now = time(NULL) + clockAhead;

    return now - now % 60;
}

/* Breaks a time into day, month, year, hour and minute, as in Nigeria. */
void schoolTime(time_t t, struct tm *out)
{
    time_t shifted = t + SCHOOL_OFFSET;

    *out = *gmtime(&shifted);       /* copied, because gmtime() reuses one memory area */
}

/* Returns 1 for a leap year, or 0 for any other year. */
static int isLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

/* Returns how many days a month has. */
static int daysInMonth(int month, int year)
{
    const int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (month == 2 && isLeapYear(year))
    {
        return 29;
    }
    return days[month - 1];
}

/*
 * Turns "08/01/2027 18:00" into a time_t.
 * Returns 1 if the text is a real date and time, or 0 if it is not.
 */
int parseDateTime(const char *text, time_t *out)
{
    char extra;
    int  day, month, year, hour, minute;
    long days = 0;
    int  i;

    if (sscanf(text, "%d/%d/%d %d:%d %c", &day, &month, &year, &hour, &minute, &extra) != 5)
    {
        return 0;
    }
    if (year < 2000 || year > 2100 || month < 1 || month > 12 ||
        day < 1 || day > daysInMonth(month, year) ||
        hour < 0 || hour > 23 || minute < 0 || minute > 59)
    {
        return 0;
    }

    for (i = 1970; i < year; i++)
    {
        days += isLeapYear(i) ? 366 : 365;
    }
    for (i = 1; i < month; i++)
    {
        days += daysInMonth(i, year);
    }
    days += day - 1;

    *out = (time_t)days * ONE_DAY + hour * 3600 + minute * 60 - SCHOOL_OFFSET;
    return 1;
}

/* Writes a time as "08/01/2027 18:00", or "-" if there is no time yet. */
void formatDateTime(time_t t, char *out, int size)
{
    struct tm parts;

    if (t == 0)
    {
        strcpy(out, "-");
        return;
    }
    schoolTime(t, &parts);
    strftime(out, (size_t)size, "%d/%m/%Y %H:%M", &parts);
}

/* Writes a length of time in words, such as "45 min", "2 h 30 min" or "1 day 4 h". */
void formatHours(double hours, char *out, int size)
{
    int minutes = (int)(hours * 60 + 0.5);
    int days = minutes / (24 * 60);

    if (days > 0)
    {
        snprintf(out, (size_t)size, "%d day%s %d h", days, days == 1 ? "" : "s", minutes / 60 % 24);
    }
    else if (minutes >= 60)
    {
        snprintf(out, (size_t)size, "%d h %d min", minutes / 60, minutes % 60);
    }
    else
    {
        snprintf(out, (size_t)size, "%d min", minutes);
    }
}

/* Returns 1 if two times fall on the same date, or 0 if they do not. */
int sameDay(time_t a, time_t b)
{
    return startOfDay(a) == startOfDay(b);
}

/* Returns 1 if two times fall in the same month of the same year. */
int sameMonth(time_t a, time_t b)
{
    struct tm first;
    struct tm second;

    schoolTime(a, &first);
    schoolTime(b, &second);
    return first.tm_year == second.tm_year && first.tm_mon == second.tm_mon;
}

/* Returns midnight at the start of the date that contains a time. */
time_t startOfDay(time_t t)
{
    return t - (t + SCHOOL_OFFSET) % ONE_DAY;
}
