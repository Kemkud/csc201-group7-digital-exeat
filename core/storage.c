/*
 * storage.c
 * Turns the records into text files, and text files back into records.
 * Each line is one record, and its fields are separated by |.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "storage.h"
#include "answers.h"
#include "dates.h"
#include "platform.h"
#include "text.h"

#define TEXT_SIZE  1900000
#define MAX_FIELDS      28

/* These are static, so only the functions in this file can use them. */
static char text[TEXT_SIZE];        /* the file that is being read or written */
static int  used;                   /* how much of it is filled               */
static int  lineStart;              /* where the current line begins          */

/* ---- Writing ---- */

/* Starts an empty file in memory. */
static void startText(void)
{
    used = 0;
    lineStart = 0;
    text[0] = '\0';
}

/* Adds one field to the current line, with a | before it if it is not the first. */
static void addField(const char *value)
{
    int length = (int)strlen(value);
    int i;

    if (used + length + 3 > TEXT_SIZE)
    {
        used = TEXT_SIZE;           /* too big: finishText() will refuse to save it */
        return;
    }
    if (used > lineStart)
    {
        text[used] = '|';
        used++;
    }
    for (i = 0; i < length; i++)
    {
        text[used + i] = value[i] == '|' || value[i] == '\n' || value[i] == '\r' ? ' ' : value[i];
    }
    used += length;
    text[used] = '\0';
}

/* Adds a whole number as a field. */
static void addNumber(int value)
{
    char number[16];

    sprintf(number, "%d", value);
    addField(number);
}

/* Adds a time as a field, such as 08/01/2027 18:00, or - if there is none. */
static void addTime(time_t value)
{
    char when[20];

    formatDateTime(value, when, sizeof when);
    addField(when);
}

/* Ends the current line. */
static void endLine(void)
{
    if (used + 2 > TEXT_SIZE)
    {
        used = TEXT_SIZE;
        return;
    }
    text[used] = '\n';
    used++;
    text[used] = '\0';
    lineStart = used;
}

/* Saves the finished text. Returns 1 if it was saved, or 0 if it was not. */
static int finishText(const char *name)
{
    return used < TEXT_SIZE && writeFile(name, text);
}

int saveStudents(const Records *r)
{
    const Student *s;
    int i;

    startText();
    for (i = 0; i < r->studentCount; i++)
    {
        s = &r->students[i];
        addField(s->matric);
        addField(s->name);
        addField(s->hall);
        addField(s->password);
        addField(s->guardianName);
        addField(s->guardianPhone);
        addField(s->guardianEmail);
        addNumber(s->academicHold);
        addNumber(s->disciplinaryHold);
        endLine();
    }
    return finishText("students.txt");
}

int saveStaff(const Records *r)
{
    int i;

    startText();
    for (i = 0; i < r->staffCount; i++)
    {
        addField(r->staff[i].id);
        addField(r->staff[i].name);
        addField(r->staff[i].password);
        addField(roleName(r->staff[i].role));
        addField(r->staff[i].hall);
        endLine();
    }
    return finishText("staff.txt");
}

int saveExeats(const Records *r)
{
    const Exeat *e;
    int i;

    startText();
    for (i = 0; i < r->exeatCount; i++)
    {
        e = &r->exeats[i];
        addNumber(e->id);
        addField(e->matric);
        addField(typeName(e->type));
        addField(e->destination);
        addField(e->reason);
        addTime(e->sentAt);
        addTime(e->leaveAt);
        addTime(e->returnBy);
        addField(statusName(e->status));
        addField(e->pin);
        addField(e->decidedBy);
        addField(e->note);
        addTime(e->exitTime);
        addTime(e->returnTime);
        addField(e->letOutBy);
        addField(e->letInBy);
        addTime(e->moreTime);
        addField(e->moreWhy);
        addField(e->town);
        addNumber(e->sharing);
        addTime(e->arrivedAt);
        addField(e->key);
        addField(e->hostelBy);
        addTime(e->hostelAt);
        addTime(e->decidedAt);
        endLine();
    }
    return finishText("exeats.txt");
}

int saveClosed(const Records *r)
{
    int i;

    startText();
    for (i = 0; i < r->closedCount; i++)
    {
        addField(r->closed[i].name);
        addTime(r->closed[i].from);
        addTime(r->closed[i].to);
        endLine();
    }
    return finishText("closed.txt");
}

int saveNotices(const Records *r)
{
    int i;

    startText();
    for (i = 0; i < r->noticeCount; i++)
    {
        addNumber(r->notices[i].id);
        addTime(r->notices[i].when);
        addField(r->notices[i].student);
        addField(r->notices[i].phone);
        addField(r->notices[i].email);
        addField(r->notices[i].text);
        addField(deliveryName(r->notices[i].delivery));
        endLine();
    }
    return finishText("messages.txt");
}

/* Saves every file. Returns 1 if all of them were saved, or 0 if any was not. */
int saveAll(const Records *r)
{
    return saveStudents(r) & saveStaff(r) & saveExeats(r) & saveClosed(r) & saveNotices(r);
}

/* ---- Reading ---- */

/*
 * Cuts a line at every | and keeps the start of each piece in fields[].
 * Returns the number of pieces. Unlike strtok(), it does not skip empty ones.
 */
static int splitLine(char *line, char *fields[], int max)
{
    int   count = 0;
    char *next = line;

    while (next != NULL && count < max)
    {
        fields[count] = next;
        count++;
        next = strchr(next, '|');
        if (next != NULL)
        {
            *next = '\0';
            next++;
        }
    }
    return count;
}

/*
 * Cuts the next line out of the text and splits it into fields.
 * *place remembers where to continue. Returns the number of fields, or 0 at the end.
 */
static int nextLine(char **place, char *fields[])
{
    char *line = *place;
    char *end;

    while (*line == '\n' || *line == '\r')
    {
        line++;
    }
    if (*line == '\0')
    {
        return 0;
    }
    end = line + strcspn(line, "\r\n");
    *place = *end == '\0' ? end : end + 1;
    *end = '\0';
    return splitLine(line, fields, MAX_FIELDS);
}

/* Reads a time field. A field that holds - means there is no time yet. */
static time_t readTime(const char *field)
{
    time_t t = 0;

    parseDateTime(field, &t);
    return t;
}

/* Each load function returns 1, or 0 if a line in the file is damaged. */
static int loadStudents(Records *r)
{
    char *field[MAX_FIELDS];
    char *place = text;
    int   count;
    Student *s;

    while ((count = nextLine(&place, field)) > 0)
    {
        if (count != 9 || r->studentCount == MAX_STUDENTS)
        {
            return 0;
        }
        s = &r->students[r->studentCount];
        copyText(s->matric, sizeof s->matric, field[0]);
        copyText(s->name, sizeof s->name, field[1]);
        copyText(s->hall, sizeof s->hall, field[2]);
        copyText(s->password, sizeof s->password, field[3]);
        copyText(s->guardianName, sizeof s->guardianName, field[4]);
        copyText(s->guardianPhone, sizeof s->guardianPhone, field[5]);
        copyText(s->guardianEmail, sizeof s->guardianEmail, field[6]);
        s->academicHold = atoi(field[7]);
        s->disciplinaryHold = atoi(field[8]);
        r->studentCount++;
    }
    return 1;
}

static int loadStaff(Records *r)
{
    char *field[MAX_FIELDS];
    char *place = text;
    int   count;
    Staff *who;

    while ((count = nextLine(&place, field)) > 0)
    {
        if (count != 5 || roleFromName(field[3]) == ROLE_NONE || r->staffCount == MAX_STAFF)
        {
            return 0;
        }
        who = &r->staff[r->staffCount];
        copyText(who->id, sizeof who->id, field[0]);
        copyText(who->name, sizeof who->name, field[1]);
        copyText(who->password, sizeof who->password, field[2]);
        who->role = roleFromName(field[3]);
        copyText(who->hall, sizeof who->hall, field[4]);
        r->staffCount++;
    }
    return 1;
}

static int loadExeats(Records *r)
{
    char *field[MAX_FIELDS];
    char *place = text;
    int   count;
    Exeat *e;

    while ((count = nextLine(&place, field)) > 0)
    {
        if ((count != 18 && count != 22 && count != 25) || r->exeatCount == MAX_EXEATS || typeFromName(field[2]) == 0 ||
            statusFromName(field[8]) == 0 || readTime(field[6]) == 0 || readTime(field[7]) == 0)
        {
            return 0;
        }
        e = &r->exeats[r->exeatCount];
        e->id = atoi(field[0]);
        copyText(e->matric, sizeof e->matric, field[1]);
        e->type = typeFromName(field[2]);
        copyText(e->destination, sizeof e->destination, field[3]);
        copyText(e->reason, sizeof e->reason, field[4]);
        e->sentAt = readTime(field[5]);
        e->leaveAt = readTime(field[6]);
        e->returnBy = readTime(field[7]);
        e->status = statusFromName(field[8]);
        copyText(e->pin, sizeof e->pin, field[9]);
        copyText(e->decidedBy, sizeof e->decidedBy, field[10]);
        copyText(e->note, sizeof e->note, field[11]);
        e->exitTime = readTime(field[12]);
        e->returnTime = readTime(field[13]);
        copyText(e->letOutBy, sizeof e->letOutBy, field[14]);
        copyText(e->letInBy, sizeof e->letInBy, field[15]);
        e->moreTime = readTime(field[16]);
        copyText(e->moreWhy, sizeof e->moreWhy, field[17]);
        if (count >= 22)                /* a file from before the map has 18 fields */
        {
            copyText(e->town, sizeof e->town, field[18]);
            e->sharing = atoi(field[19]);
            e->arrivedAt = readTime(field[20]);
            copyText(e->key, sizeof e->key, field[21]);
        }
        if (count == 25)                /* one from before the hostel approved has 22 */
        {
            copyText(e->hostelBy, sizeof e->hostelBy, field[22]);
            e->hostelAt = readTime(field[23]);
            e->decidedAt = readTime(field[24]);
        }
        r->exeatCount++;
    }
    return 1;
}

static int loadClosed(Records *r)
{
    char *field[MAX_FIELDS];
    char *place = text;
    int   count;

    while ((count = nextLine(&place, field)) > 0)
    {
        if (count != 3 || r->closedCount == MAX_CLOSED)
        {
            return 0;
        }
        copyText(r->closed[r->closedCount].name, sizeof r->closed[0].name, field[0]);
        r->closed[r->closedCount].from = readTime(field[1]);
        r->closed[r->closedCount].to = readTime(field[2]);
        r->closedCount++;
    }
    return 1;
}

static int loadNotices(Records *r)
{
    char *field[MAX_FIELDS];
    char *place = text;
    int   count;
    Notice *n;

    while ((count = nextLine(&place, field)) > 0)
    {
        if (count != 7 || r->noticeCount == MAX_NOTICES)
        {
            return 0;
        }
        n = &r->notices[r->noticeCount];
        n->id = atoi(field[0]);
        n->when = readTime(field[1]);
        copyText(n->student, sizeof n->student, field[2]);
        copyText(n->phone, sizeof n->phone, field[3]);
        copyText(n->email, sizeof n->email, field[4]);
        copyText(n->text, sizeof n->text, field[5]);
        n->delivery = deliveryFromName(field[6]);
        r->noticeCount++;
    }
    return 1;
}

/* Returns 1 if every exeat belongs to a student who is on record. */
static int everyExeatHasStudent(const Records *r)
{
    int i, j, found;

    for (i = 0; i < r->exeatCount; i++)
    {
        found = 0;
        for (j = 0; j < r->studentCount && !found; j++)
        {
            found = strcmp(r->students[j].matric, r->exeats[i].matric) == 0;
        }
        if (!found)
        {
            return 0;
        }
    }
    return 1;
}

/*
 * Loads every file.
 * Returns 1 if all is well, 0 if there are no records yet, or -1 if a file is damaged.
 */
int loadAll(Records *r)
{
    memset(r, 0, sizeof *r);

    if (readFile("staff.txt", text, TEXT_SIZE) == -1)
    {
        return 0;                   /* nothing has been saved yet */
    }
    if (!loadStaff(r) || r->staffCount == 0)
    {
        return -1;
    }
    if (readFile("students.txt", text, TEXT_SIZE) != -1 && !loadStudents(r))
    {
        return -1;
    }
    if (readFile("exeats.txt", text, TEXT_SIZE) != -1 && !loadExeats(r))
    {
        return -1;
    }
    if (readFile("closed.txt", text, TEXT_SIZE) != -1 && !loadClosed(r))
    {
        return -1;
    }
    if (readFile("messages.txt", text, TEXT_SIZE) != -1 && !loadNotices(r))
    {
        return -1;
    }
    return everyExeatHasStudent(r) ? 1 : -1;
}
