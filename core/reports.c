/*
 * reports.c
 * Counts the records for Student Affairs, and turns them into a file that
 * Excel can open.
 */
#include <stdio.h>
#include <string.h>
#include "reports.h"
#include "answers.h"
#include "dates.h"
#include "records.h"

/* Returns how many exeats have a certain status. */
int countStatus(const Records *r, int status)
{
    int total = 0;
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        if (r->exeats[i].status == status)
        {
            total++;
        }
    }
    return total;
}

/* Returns how many students are off campus. An empty hall means all halls. */
int countOut(const Records *r, const char *hall)
{
    const Exeat *e;
    int total = 0;
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        e = &r->exeats[i];
        if ((e->status == ST_OUT || e->status == ST_OVERDUE) &&
            (hall[0] == '\0' || strcmp(r->students[findStudent(r, e->matric)].hall, hall) == 0))
        {
            total++;
        }
    }
    return total;
}

/* Returns the percentage of finished trips that ended on time. */
float onTimeRate(const Records *r)
{
    int onTime = countStatus(r, ST_RETURNED);
    int late = countStatus(r, ST_RETURNED_LATE);

    if (onTime + late == 0)
    {
        return 0.0f;
    }
    return 100.0f * (float)onTime / (float)(onTime + late);
}

/* ---- The Excel file. A CSV file has one record on each line, with commas between. ---- */

/* Adds one cell. Returns the new length, or size if there is no room left. */
static int addCell(char *out, int used, int size, const char *text, int last)
{
    int i;

    if (used + (int)strlen(text) * 2 + 6 > size)
    {
        return size;
    }
    out[used++] = '"';
    if (text[0] != '\0' && strchr("=+-@", text[0]) != NULL && text[1] != '\0')
    {
        out[used++] = '\'';                 /* stops Excel from running it as a formula */
    }
    for (i = 0; text[i] != '\0'; i++)
    {
        if (text[i] == '"')
        {
            out[used++] = '"';              /* a " inside a cell is written twice */
        }
        out[used++] = text[i];
    }
    out[used++] = '"';
    out[used++] = last ? '\n' : ',';
    out[used] = '\0';
    return used;
}

/*
 * Writes every exeat as a CSV text.
 * Returns the length of the text, or 0 if it did not fit.
 */
int writeCsv(const Records *r, char *out, int size)
{
    const char *titles[] = { "No.", "Matric no.", "Student", "Hall", "Type", "Destination", "Reason",
                             "Leaves", "Back by", "Status", "Hostel approval", "Last answer", "Time out", "Time in", "Note" };
    const Student *s;
    const Exeat   *e;
    char number[16], times[4][20];
    int  used = 0;
    int  i;

    for (i = 0; i < 15; i++)
    {
        used = addCell(out, used, size, titles[i], i == 14);
    }
    for (i = 0; i < r->exeatCount && used < size; i++)
    {
        e = &r->exeats[i];
        s = &r->students[findStudent(r, e->matric)];
        sprintf(number, "%d", e->id);
        formatDateTime(e->leaveAt, times[0], sizeof times[0]);
        formatDateTime(e->returnBy, times[1], sizeof times[1]);
        formatDateTime(e->exitTime, times[2], sizeof times[2]);
        formatDateTime(e->returnTime, times[3], sizeof times[3]);

        used = addCell(out, used, size, number, 0);
        used = addCell(out, used, size, s->matric, 0);
        used = addCell(out, used, size, s->name, 0);
        used = addCell(out, used, size, s->hall, 0);
        used = addCell(out, used, size, typeName(e->type), 0);
        used = addCell(out, used, size, e->destination, 0);
        used = addCell(out, used, size, e->reason, 0);
        used = addCell(out, used, size, times[0], 0);
        used = addCell(out, used, size, times[1], 0);
        used = addCell(out, used, size, statusName(e->status), 0);
        used = addCell(out, used, size, e->hostelBy, 0);
        used = addCell(out, used, size, e->decidedBy, 0);
        used = addCell(out, used, size, times[2], 0);
        used = addCell(out, used, size, times[3], 0);
        used = addCell(out, used, size, e->note, 1);        /* such as why it was refused */
    }
    return used < size ? used : 0;
}
