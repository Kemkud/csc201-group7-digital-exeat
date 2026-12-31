/*
 * views.c
 * Writes what each kind of user sees. The web pages only draw it: every decision
 * about who sees what is made here, so a changed web page cannot show more.
 * Each show function returns 200, the number that means "all is well" on the web.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "views.h"
#include "form.h"
#include "json.h"
#include "map.h"
#include "practice.h"
#include "../../core/answers.h"
#include "../../core/approval.h"
#include "../../core/dates.h"
#include "../../core/notify.h"
#include "../../core/records.h"
#include "../../core/reports.h"
#include "../../core/rules.h"
#include "../../lib/qrcodegen.h"

#define MOST_MOVES 12
#define MOST_ROWS  150

/* ---- Short answers ---- */

/* Writes a short answer: done or not, and a sentence that explains it. */
int reply(int answer, const char *done)
{
    jsonOpen(NULL, '{');
    jsonYesNo("ok", answer == ALLOWED);
    jsonText("message", answer == ALLOWED ? done : answerText(answer));
    jsonClose('}');
    return 200;
}

/* Writes a refusal that has nothing to do with the exeat rules. */
int refuse(int code, const char *message)
{
    jsonOpen(NULL, '{');
    jsonYesNo("ok", 0);
    jsonText("message", message);
    jsonClose('}');
    return code;
}

/* ---- Small parts that several pages share ---- */

/* Returns a staff member's name, or the ID if that person has been removed. */
static const char *staffName(const Records *r, const char *id)
{
    int i = findStaff(r, id);

    return i == -1 ? id : r->staff[i].name;
}

/* Returns the name of a hall's warden, or "" if the hall has none. */
static const char *wardenOf(const Records *r, const char *hall)
{
    int i;

    for (i = 0; i < r->staffCount; i++)
    {
        if (r->staff[i].role == ROLE_WARDEN && strcmp(r->staff[i].hall, hall) == 0)
        {
            return r->staff[i].name;
        }
    }
    return "";
}

/* Returns the place that has to answer a request, or the place that refused it, or "". */
static const char *officeOf(const Records *r, const Exeat *e)
{
    int i = findStaff(r, e->decidedBy);

    if (e->status == ST_PENDING)
    {
        return placeName(whoseTurn(r, e) == ROLE_WARDEN ? PL_HOSTEL : PL_AFFAIRS);
    }
    if (e->status == ST_REFUSED && i != -1)
    {
        return placeName(r->staff[i].role == ROLE_WARDEN ? PL_HOSTEL : PL_AFFAIRS);
    }
    return "";
}

/* Writes who is asking. */
static void putMe(const Request *q)
{
    jsonOpen("me", '{');
    jsonText("id", q->student != NULL ? q->student->matric : q->staff->id);
    jsonText("name", q->student != NULL ? q->student->name : q->staff->name);
    jsonText("role", roleName(q->role));
    jsonText("hall", q->student != NULL ? q->student->hall : q->staff->hall);
    jsonClose('}');
}

/* Writes the facts about one exeat that everybody who sees it may know. */
static void putExeat(const Request *q, const Exeat *e)
{
    char late[24] = "";

    if (e->exitTime != 0 && hoursLate(e, q->now) > 0)
    {
        formatHours(hoursLate(e, q->now), late, sizeof late);
    }
    jsonNumber("id", e->id);
    jsonText("type", typeName(e->type));
    jsonText("destination", e->destination);
    jsonText("town", e->town);
    jsonText("reason", e->reason);
    jsonNumber("sentAt", (double)e->sentAt);
    jsonNumber("leaveAt", (double)e->leaveAt);
    jsonNumber("returnBy", (double)e->returnBy);
    jsonText("status", statusName(e->status));
    jsonText("office", officeOf(q->r, e));
    jsonText("hostelBy", staffName(q->r, e->hostelBy));
    jsonNumber("hostelAt", (double)e->hostelAt);
    jsonText("decidedBy", staffName(q->r, e->decidedBy));
    jsonText("note", e->note);
    jsonNumber("exitTime", (double)e->exitTime);
    jsonNumber("returnTime", (double)e->returnTime);
    jsonText("letOutBy", staffName(q->r, e->letOutBy));
    jsonText("letInBy", staffName(q->r, e->letInBy));
    jsonNumber("moreTime", (double)e->moreTime);
    jsonText("moreWhy", e->moreWhy);
    jsonText("late", late);
}

/* Writes who the exeat belongs to. Security does not need the guardian or the holds. */
static void putStudent(const Request *q, const Exeat *e)
{
    const Student *s = &q->r->students[findStudent(q->r, e->matric)];

    jsonText("name", s->name);
    jsonText("matric", s->matric);
    jsonText("hall", s->hall);
    if (q->role != ROLE_SECURITY)
    {
        jsonText("guardian", s->guardianName);
        jsonText("phone", s->guardianPhone);
        jsonYesNo("academic", s->academicHold);
        jsonYesNo("disciplinary", s->disciplinaryHold);
    }
}

/* Writes who has agreed so far: the hostel, Student Affairs and the main gate. */
static void putSteps(const Request *q, const Exeat *e)
{
    static const char *states[] = { "later", "waits", "done", "skipped" };
    Step steps[PLACES];
    int  i;

    readSteps(q->r, e, steps);
    jsonOpen("steps", '[');
    for (i = 0; i < PLACES; i++)
    {
        jsonOpen(NULL, '{');
        jsonText("place", placeName(i));
        jsonText("state", states[steps[i].state]);
        jsonText("by", staffName(q->r, steps[i].by));
        jsonNumber("when", (double)steps[i].when);
        jsonClose('}');
    }
    jsonClose(']');
}

/* Writes a QR code as one long row of 0 and 1. The page draws the squares. */
void putQr(const char *name, const char *text)
{
    uint8_t qr[qrcodegen_BUFFER_LEN_FOR_VERSION(10)];
    uint8_t temp[qrcodegen_BUFFER_LEN_FOR_VERSION(10)];
    char    squares[57 * 57 + 1];
    int     used = 0;
    int     size, x, y;

    if (!qrcodegen_encodeText(text, temp, qr, qrcodegen_Ecc_MEDIUM, 1, 10, qrcodegen_Mask_AUTO, true))
    {
        return;
    }
    size = qrcodegen_getSize(qr);
    for (y = 0; y < size; y++)
    {
        for (x = 0; x < size; x++)
        {
            squares[used] = qrcodegen_getModule(qr, x, y) ? '1' : '0';
            used++;
        }
    }
    squares[used] = '\0';
    jsonText(name, squares);
}

/* ---- Tests that choose which exeats go in a list ---- */

static int isMine(const Request *q, const Exeat *e)
{
    return strcmp(e->matric, q->student->matric) == 0;
}

static int isWaiting(const Request *q, const Exeat *e)
{
    return canDecide(q->r, e, q->staff);
}

static int wantsMoreTime(const Request *q, const Exeat *e)
{
    return canGiveTime(e, q->staff);
}

/* A warden sees the students of one hall. Student Affairs sees everybody. */
static int isOut(const Request *q, const Exeat *e)
{
    int i = findStudent(q->r, e->matric);

    return (e->status == ST_OUT || e->status == ST_OVERDUE) &&
           (q->role != ROLE_WARDEN || strcmp(q->r->students[i].hall, q->staff->hall) == 0);
}

static int isAnsweredByMe(const Request *q, const Exeat *e)
{
    return strcmp(e->hostelBy, q->staff->id) == 0 || strcmp(e->decidedBy, q->staff->id) == 0;
}

/* Everything, or one student's exeats if the page sent a matric number. */
static int isAskedFor(const Request *q, const Exeat *e)
{
    char matric[16];

    (void)q;
    getId("matric", matric, sizeof matric);
    return matric[0] == '\0' || strcmp(e->matric, matric) == 0;
}

/*
 * Writes a list of exeats, newest first.
 * fits: the test that an exeat must pass to be in this list.
 * most: how many the list may hold.
 */
static void putList(const Request *q, const char *name,
                    int (*fits)(const Request *, const Exeat *), int most)
{
    int written = 0;
    int i;

    jsonOpen(name, '[');
    for (i = q->r->exeatCount - 1; i >= 0 && written < most; i--)
    {
        if (fits(q, &q->r->exeats[i]))
        {
            jsonOpen(NULL, '{');
            putExeat(q, &q->r->exeats[i]);
            putStudent(q, &q->r->exeats[i]);
            if (q->role == ROLE_AFFAIRS && fits == isOut)
            {
                putJourney(q, &q->r->exeats[i], 0);     /* only Student Affairs sees where */
            }
            jsonClose('}');
            written++;
        }
    }
    jsonClose(']');
}

/* ---- The first page of each kind of user ---- */

/* The student: what can be asked for now, the closed dates, and every exeat so far. */
static void studentHome(const Request *q)
{
    const Student *s = q->student;
    const Exeat   *e;
    char phone[16];
    int  written = 0;
    int  type, answer, i;

    maskPhone(s->guardianPhone, phone);
    jsonText("guardian", s->guardianName);
    jsonText("phone", phone);
    jsonYesNo("academic", s->academicHold);
    jsonYesNo("disciplinary", s->disciplinaryHold);
    jsonText("warden", wardenOf(q->r, s->hall));
    jsonNumber("notice", NOTICE_HOURS);
    jsonNumber("perMonth", HOME_PER_MONTH);

    jsonOpen("types", '[');
    for (type = DAY; type <= EMERGENCY; type++)
    {
        answer = checkStanding(q->r, s, type);
        jsonOpen(NULL, '{');
        jsonText("name", typeName(type));
        jsonText("why", answer == ALLOWED ? "" : answerText(answer));
        jsonClose('}');
    }
    jsonClose(']');

    jsonOpen("closed", '[');
    for (i = 0; i < q->r->closedCount; i++)
    {
        if (q->r->closed[i].to >= q->now)
        {
            jsonOpen(NULL, '{');
            jsonText("name", q->r->closed[i].name);
            jsonNumber("from", (double)q->r->closed[i].from);
            jsonNumber("to", (double)q->r->closed[i].to);
            jsonClose('}');
        }
    }
    jsonClose(']');

    jsonOpen("exeats", '[');
    for (i = q->r->exeatCount - 1; i >= 0 && written < MOST_ROWS; i--)
    {
        e = &q->r->exeats[i];
        if (isMine(q, e))
        {
            jsonOpen(NULL, '{');
            putExeat(q, e);
            if (e->status == ST_PENDING || isUsable(e))
            {
                putSteps(q, e);
            }
            if (isUsable(e))
            {
                jsonText("pin", e->pin);        /* only the student ever sees the PIN */
                putQr("qr", e->pin);
                jsonNumber("sharing", e->sharing);
                putJourney(q, e, 1);
            }
            jsonClose('}');
            written++;
        }
    }
    jsonClose(']');
}

static void wardenHome(const Request *q)
{
    putList(q, "waiting", isWaiting, MOST_ROWS);
    putList(q, "out", isOut, MOST_ROWS);
    putList(q, "decided", isAnsweredByMe, 10);
}

/* Returns 1 if no student before this one in the list lives in the same hall. */
static int isFirstOfHall(const Records *r, int position)
{
    int i;

    for (i = 0; i < position; i++)
    {
        if (strcmp(r->students[i].hall, r->students[position].hall) == 0)
        {
            return 0;
        }
    }
    return 1;
}

/* Writes one line for each hall: its warden, its students, and who is out. */
static void putHalls(const Records *r)
{
    const char *hall;
    int total, i, j;

    jsonOpen("halls", '[');
    for (i = 0; i < r->studentCount; i++)
    {
        if (!isFirstOfHall(r, i))
        {
            continue;
        }
        hall = r->students[i].hall;
        total = 0;
        for (j = 0; j < r->studentCount; j++)
        {
            total += strcmp(r->students[j].hall, hall) == 0;
        }
        jsonOpen(NULL, '{');
        jsonText("name", hall);
        jsonText("warden", wardenOf(r, hall));
        jsonNumber("students", total);
        jsonNumber("out", countOut(r, hall));
        jsonClose('}');
    }
    jsonClose(']');
}

static void putClosed(const Records *r)
{
    int i;

    jsonOpen("closed", '[');
    for (i = 0; i < r->closedCount; i++)
    {
        jsonOpen(NULL, '{');
        jsonText("name", r->closed[i].name);
        jsonNumber("from", (double)r->closed[i].from);
        jsonNumber("to", (double)r->closed[i].to);
        jsonClose('}');
    }
    jsonClose(']');
}

static void affairsHome(const Request *q)
{
    int status;

    jsonNumber("students", q->r->studentCount);
    jsonNumber("onTime", onTimeRate(q->r));
    jsonOpen("counts", '{');
    for (status = ST_PENDING; status <= ST_RETURNED_LATE; status++)
    {
        jsonNumber(statusName(status), countStatus(q->r, status));
    }
    jsonClose('}');
    putHalls(q->r);
    putClosed(q->r);
    putList(q, "waiting", isWaiting, MOST_ROWS);
    putList(q, "more", wantsMoreTime, MOST_ROWS);
    putList(q, "out", isOut, MOST_ROWS);
}

/* One movement through the gate */
typedef struct {
    time_t       when;
    const Exeat *e;
    int          out;               /* 1 for an exit, 0 for a return */
} Move;

/* Tells qsort() which of two movements comes first: the later one. */
static int laterFirst(const void *a, const void *b)
{
    const Move *first = a;
    const Move *second = b;

    return first->when < second->when ? 1 : first->when > second->when ? -1 : 0;
}

/* Security: how many students are out, and the last movements through the gate. */
static void gateHome(const Request *q)
{
    static Move moves[MAX_EXEATS * 2];
    const Student *s;
    int count = 0;
    int i;

    for (i = 0; i < q->r->exeatCount; i++)
    {
        if (q->r->exeats[i].exitTime != 0)
        {
            moves[count].when = q->r->exeats[i].exitTime;
            moves[count].e = &q->r->exeats[i];
            moves[count].out = 1;
            count++;
        }
        if (q->r->exeats[i].returnTime != 0)
        {
            moves[count].when = q->r->exeats[i].returnTime;
            moves[count].e = &q->r->exeats[i];
            moves[count].out = 0;
            count++;
        }
    }
    qsort(moves, (size_t)count, sizeof moves[0], laterFirst);

    jsonNumber("outNow", countOut(q->r, ""));
    jsonNumber("overdue", countStatus(q->r, ST_OVERDUE));
    jsonOpen("moves", '[');
    for (i = 0; i < count && i < MOST_MOVES; i++)
    {
        s = &q->r->students[findStudent(q->r, moves[i].e->matric)];
        jsonOpen(NULL, '{');
        jsonText("name", s->name);
        jsonText("matric", s->matric);
        jsonNumber("when", (double)moves[i].when);
        jsonYesNo("out", moves[i].out);
        jsonYesNo("late", !moves[i].out && moves[i].e->status == ST_RETURNED_LATE);
        jsonClose('}');
    }
    jsonClose(']');
}

/* Returns the status of a student's open exeat, or "" if there is none. */
static const char *openStatus(const Records *r, const char *matric)
{
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        if (strcmp(r->exeats[i].matric, matric) == 0 &&
            (r->exeats[i].status == ST_PENDING || isUsable(&r->exeats[i])))
        {
            return statusName(r->exeats[i].status);
        }
    }
    return "";
}

/* Practice copies only: who can be played, and what is special about each person. */
static void putPeople(const Records *r)
{
    const Student *s;
    int i;

    jsonOpen("people", '[');
    for (i = 0; i < r->studentCount; i++)
    {
        s = &r->students[i];
        jsonOpen(NULL, '{');
        jsonText("id", s->matric);
        jsonText("name", s->name);
        jsonText("role", roleName(ROLE_STUDENT));
        jsonText("note", s->academicHold || s->disciplinaryHold ? "On hold" : openStatus(r, s->matric));
        jsonClose('}');
    }
    for (i = 0; i < r->staffCount; i++)
    {
        jsonOpen(NULL, '{');
        jsonText("id", r->staff[i].id);
        jsonText("name", r->staff[i].name);
        jsonText("role", roleName(r->staff[i].role));
        jsonText("note", "");
        jsonClose('}');
    }
    jsonClose(']');
}

int showPeople(Request *q)
{
    jsonOpen(NULL, '{');
    jsonYesNo("ok", 1);
    jsonNumber("now", (double)q->now);
    putPeople(q->r);
    jsonClose('}');
    return 200;
}

/* The first page of whoever is logged in. */
int showHome(Request *q)
{
    jsonOpen(NULL, '{');
    jsonYesNo("ok", 1);
    jsonNumber("now", (double)q->now);
    putMe(q);
    switch (q->role)
    {
        case ROLE_STUDENT:  studentHome(q); break;
        case ROLE_WARDEN:   wardenHome(q);  break;
        case ROLE_AFFAIRS:  affairsHome(q); break;
        case ROLE_SECURITY: gateHome(q);    break;
    }
    if (isPractice())
    {
        putPeople(q->r);
    }
    jsonClose('}');
    return 200;
}

/* ---- The other pages ---- */

/* Security: one pass, and what may be done with it: "out", "in" or nothing. */
int showPass(Request *q, const Exeat *e, const char *can, const char *message)
{
    jsonOpen(NULL, '{');
    jsonYesNo("ok", 1);
    jsonText("can", can);
    jsonText("message", message);
    jsonOpen("pass", '{');
    putExeat(q, e);
    putStudent(q, e);
    putSteps(q, e);
    jsonYesNo("sharing", e->sharing != SH_OFF);     /* only if it is on, never where */
    jsonClose('}');
    jsonClose('}');
    return 200;
}

/* Student Affairs: every student. */
int showStudents(Request *q)
{
    const Student *s;
    int i;

    jsonOpen(NULL, '{');
    jsonYesNo("ok", 1);
    jsonOpen("students", '[');
    for (i = 0; i < q->r->studentCount; i++)
    {
        s = &q->r->students[i];
        jsonOpen(NULL, '{');
        jsonText("matric", s->matric);
        jsonText("name", s->name);
        jsonText("hall", s->hall);
        jsonText("guardian", s->guardianName);
        jsonText("phone", s->guardianPhone);
        jsonText("email", s->guardianEmail);
        jsonYesNo("academic", s->academicHold);
        jsonYesNo("disciplinary", s->disciplinaryHold);
        jsonText("status", openStatus(q->r, s->matric));
        jsonClose('}');
    }
    jsonClose(']');
    jsonClose('}');
    return 200;
}

/* Student Affairs: every staff member. Passwords never leave this program. */
int showStaff(Request *q)
{
    int i;

    jsonOpen(NULL, '{');
    jsonYesNo("ok", 1);
    jsonOpen("staff", '[');
    for (i = 0; i < q->r->staffCount; i++)
    {
        jsonOpen(NULL, '{');
        jsonText("id", q->r->staff[i].id);
        jsonText("name", q->r->staff[i].name);
        jsonText("role", roleName(q->r->staff[i].role));
        jsonText("hall", q->r->staff[i].hall);
        jsonClose('}');
    }
    jsonClose(']');
    jsonClose('}');
    return 200;
}

/* Student Affairs: the messages to guardians, newest first. */
int showMessages(Request *q)
{
    const Notice *n;
    int i;

    jsonOpen(NULL, '{');
    jsonYesNo("ok", 1);
    jsonOpen("messages", '[');
    for (i = q->r->noticeCount - 1; i >= 0; i--)
    {
        n = &q->r->notices[i];
        jsonOpen(NULL, '{');
        jsonNumber("when", (double)n->when);
        jsonText("student", n->student);
        jsonText("phone", n->phone);
        jsonText("email", n->email);
        jsonText("text", n->text);
        jsonText("delivery", deliveryName(n->delivery));
        jsonClose('}');
    }
    jsonClose(']');
    jsonClose('}');
    return 200;
}

/* Practice copies only: the messages on the phone of one student's guardian. */
int showInbox(Request *q)
{
    const Notice *n;
    char matric[16];
    int  i, j;

    getId("matric", matric, sizeof matric);
    i = findStudent(q->r, matric);
    if (i == -1)
    {
        return reply(NOT_FOUND, "");
    }
    jsonOpen(NULL, '{');
    jsonYesNo("ok", 1);
    jsonNumber("now", (double)q->now);
    jsonText("guardian", q->r->students[i].guardianName);
    jsonOpen("messages", '[');
    for (j = 0; j < q->r->noticeCount; j++)
    {
        n = &q->r->notices[j];
        if (strcmp(n->phone, q->r->students[i].guardianPhone) == 0)
        {
            jsonOpen(NULL, '{');
            jsonNumber("when", (double)n->when);
            jsonText("text", n->text);
            jsonClose('}');
        }
    }
    jsonClose(']');
    jsonClose('}');
    return 200;
}

/* Student Affairs: old and new exeats of everybody, or of one student. */
int showHistory(Request *q)
{
    jsonOpen(NULL, '{');
    jsonYesNo("ok", 1);
    putList(q, "exeats", isAskedFor, MOST_ROWS);
    jsonClose('}');
    return 200;
}
