/*
 * test_core.c
 * Tests every rule without opening the menus or the website, so a broken rule is
 * found at once. Each check compares what a function returned with what it should.
 */
#include <stdio.h>
#include <string.h>
#include "../core/answers.h"
#include "../core/approval.h"
#include "../core/auth.h"
#include "../core/dates.h"
#include "../core/gate.h"
#include "../core/platform.h"
#include "../core/records.h"
#include "../core/reports.h"
#include "../core/requests.h"
#include "../core/rules.h"
#include "../core/sample.h"
#include "../core/status.h"
#include "../core/storage.h"
#include "../core/text.h"
#include "../terminal/folder.h"

static Records r;                   /* static, because it is too big for the stack */
static int passed = 0;
static int failed = 0;

/* Counts one check and prints it only if it failed. */
static void check(const char *what, int correct)
{
    if (correct)
    {
        passed++;
    }
    else
    {
        failed++;
        printf("FAILED: %s\n", what);
    }
}

/* Makes a time from text, to keep the tests short. */
static time_t at(const char *text)
{
    time_t t = 0;

    parseDateTime(text, &t);
    return t;
}

/* Makes a request that has not been sent yet. */
static Exeat wanted(int type, const char *leave, const char *back)
{
    Exeat e;

    memset(&e, 0, sizeof e);
    strcpy(e.destination, "Ibadan");
    strcpy(e.reason, "Family event");
    e.type = type;
    e.leaveAt = at(leave);
    e.returnBy = at(back);
    return e;
}

/* The people that most tests use. */
#define AISHA  (&r.students[0])     /* clear, Hall 2              */
#define TUNDE  (&r.students[1])     /* disciplinary hold, Hall 1  */
#define SAMUEL (&r.students[5])     /* academic hold, Hall 1      */
#define WARDEN1 (&r.staff[0])
#define WARDEN2 (&r.staff[1])
#define AFFAIRS (&r.staff[2])
#define GATE    (&r.staff[3])

/* Starts again with the sample people and no exeats. */
static void startAgain(void)
{
    loadSample(&r, at("04/01/2027 09:00"));
    r.exeatCount = 0;
    r.noticeCount = 0;
}

static void testDates(void)
{
    struct tm parts;
    char      text[20];
    time_t    t = 0;

    check("a real date is accepted", parseDateTime("08/01/2027 18:00", &t) == 1);
    check("18:00 in Nigeria is 17:00 UTC", t == (time_t)1799427600);
    formatDateTime(t, text, sizeof text);
    check("a time is written back the same", strcmp(text, "08/01/2027 18:00") == 0);
    schoolTime(t, &parts);
    check("8 January 2027 is a Friday", parts.tm_wday == 5);
    check("29 February 2028 is accepted", parseDateTime("29/02/2028 10:00", &t) == 1);
    check("29 February 2100 is refused", parseDateTime("29/02/2100 10:00", &t) == 0);
    check("31 February is refused", parseDateTime("31/02/2027 10:00", &t) == 0);
    check("29 February 2027 is refused", parseDateTime("29/02/2027 10:00", &t) == 0);
    check("month 13 is refused", parseDateTime("08/13/2027 10:00", &t) == 0);
    check("day 0 is refused", parseDateTime("00/01/2027 10:00", &t) == 0);
    check("25:00 is refused", parseDateTime("08/01/2027 25:00", &t) == 0);
    check("a missing time is refused", parseDateTime("08/01/2027", &t) == 0);
    check("a short year is refused", parseDateTime("08/01/27 10:00", &t) == 0);
    check("extra letters are refused", parseDateTime("08/01/2027 10:00pm", &t) == 0);
    check("same date", sameDay(at("08/01/2027 00:01"), at("08/01/2027 23:59")) == 1);
    check("one minute past midnight is another date",
          sameDay(at("08/01/2027 23:59"), at("09/01/2027 00:00")) == 0);
    check("same month", sameMonth(at("01/01/2027 00:00"), at("31/01/2027 23:59")) == 1);
    check("another month", sameMonth(at("31/01/2027 23:59"), at("01/02/2027 00:00")) == 0);
    check("the same month of another year", sameMonth(at("08/01/2027 10:00"), at("08/01/2028 10:00")) == 0);
}

static void testText(void)
{
    char out[8];

    copyText(out, sizeof out, "  Ilesa  ");
    check("spaces at both ends are removed", strcmp(out, "Ilesa") == 0);
    copyText(out, sizeof out, "Osogbo town");
    check("a long text is cut to fit", strcmp(out, "Osogbo") == 0);
    copyText(out, sizeof out, "a|b\nc");
    check("| and line breaks are replaced", strcmp(out, "a/b c") == 0);
    copyText(out, sizeof out, "abcde\xE1\xBB\x8D");
    check("a letter of 3 bytes is not cut in half", strcmp(out, "abcde") == 0);
    copyText(out, sizeof out, "abcd\xE1\xBB\x8D");
    check("a letter of 3 bytes that fits is kept", strcmp(out, "abcd\xE1\xBB\x8D") == 0);
    copyText(out, sizeof out, "   ");
    check("only spaces is empty", out[0] == '\0');
}

static void testEligibility(void)
{
    time_t now = at("04/01/2027 09:00");
    Exeat  e;

    startAgain();
    e = wanted(HOME, "08/01/2027 14:00", "10/01/2027 18:00");
    check("a good home request is allowed", checkEligibility(&r, AISHA, &e, now) == ALLOWED);
    check("disciplinary hold blocks", checkStanding(&r, TUNDE, HOME) == DISCIPLINARY_HOLD);
    check("academic hold blocks", checkStanding(&r, SAMUEL, DAY) == ACADEMIC_HOLD);
    check("an emergency skips a hold", checkStanding(&r, TUNDE, EMERGENCY) == ALLOWED);

    e = wanted(HOME, "06/01/2027 09:00", "08/01/2027 18:00");
    check("exactly 48 hours is enough", checkEligibility(&r, AISHA, &e, now) == ALLOWED);
    e = wanted(HOME, "06/01/2027 08:59", "08/01/2027 18:00");
    check("47 hours 59 minutes is not", checkEligibility(&r, AISHA, &e, now) == SHORT_NOTICE);
    e = wanted(EMERGENCY, "04/01/2027 10:00", "08/01/2027 18:00");
    check("an emergency needs no notice", checkEligibility(&r, AISHA, &e, now) == ALLOWED);
    e = wanted(DAY, "04/01/2027 10:00", "04/01/2027 18:00");
    check("a day exeat can be for today", checkEligibility(&r, AISHA, &e, now) == ALLOWED);
    e = wanted(DAY, "04/01/2027 08:00", "04/01/2027 08:59");
    check("a trip that is already over is refused", checkEligibility(&r, AISHA, &e, now) == RETURN_FIRST);
    e = wanted(DAY, "04/01/2027 10:00", "05/01/2027 10:00");
    check("a day exeat cannot last two dates", checkEligibility(&r, AISHA, &e, now) == NOT_SAME_DAY);
    e = wanted(HOME, "08/01/2027 08:00", "08/01/2027 18:00");
    check("a home exeat must be overnight", checkEligibility(&r, AISHA, &e, now) == NOT_OVERNIGHT);
    e = wanted(DAY, "03/01/2027 10:00", "03/01/2027 18:00");
    check("yesterday is refused", checkEligibility(&r, AISHA, &e, now) == DATE_PASSED);
    e = wanted(HOME, "10/01/2027 14:00", "08/01/2027 18:00");
    check("returning before leaving is refused", checkEligibility(&r, AISHA, &e, now) == RETURN_FIRST);
}

static void testClosedDates(void)
{
    time_t     now = at("04/01/2027 09:00");
    ClosedDate exams = { "Exam weeks", 0, 0 };
    Exeat      e;

    startAgain();
    check("closed dates need a start", addClosed(&r, &exams) == BAD_DATES);
    exams.from = at("18/01/2027 00:00");
    exams.to = at("29/01/2027 23:59");
    check("closed dates are added", addClosed(&r, &exams) == ALLOWED && r.closedCount == 1);

    e = wanted(HOME, "15/01/2027 14:00", "17/01/2027 23:59");
    check("a trip that ends before is allowed", checkEligibility(&r, AISHA, &e, now) == ALLOWED);
    e = wanted(HOME, "15/01/2027 14:00", "18/01/2027 00:00");
    check("a trip that runs into closed dates is refused", checkEligibility(&r, AISHA, &e, now) == CLOSED_PERIOD);
    e = wanted(HOME, "10/01/2027 14:00", "05/02/2027 18:00");
    check("a trip around closed dates is refused", checkEligibility(&r, AISHA, &e, now) == CLOSED_PERIOD);
    e = wanted(HOME, "30/01/2027 00:00", "31/01/2027 18:00");
    check("a trip that starts after is allowed", checkEligibility(&r, AISHA, &e, now) == ALLOWED);
    e = wanted(DAY, "20/01/2027 10:00", "20/01/2027 18:00");
    check("a day exeat is allowed on closed dates", checkEligibility(&r, AISHA, &e, now) == ALLOWED);
    e = wanted(EMERGENCY, "20/01/2027 10:00", "22/01/2027 18:00");
    check("an emergency is allowed on closed dates", checkEligibility(&r, AISHA, &e, now) == ALLOWED);
    check("closed dates are removed", removeClosed(&r, 0) == ALLOWED && r.closedCount == 0);
    check("nothing is left to remove", removeClosed(&r, 0) == NOT_FOUND);
}

static void testOneTrip(void)
{
    time_t now = at("04/01/2027 09:00");
    Exeat  e = wanted(HOME, "08/01/2027 14:00", "10/01/2027 18:00");
    Exeat *mine = &r.exeats[0];
    char   pin[7];
    int    id = 0;

    startAgain();
    check("the request is sent", applyForExeat(&r, AISHA, &e, now, &id) == ALLOWED && id == 1);
    check("it is pending", mine->status == ST_PENDING && mine->pin[0] == '\0');
    check("only one open exeat", applyForExeat(&r, AISHA, &e, now, &id) == OPEN_EXEAT);

    check("a warden cannot approve a home exeat", approveExeat(&r, 1, WARDEN2, now) == NOT_YOURS);
    check("security cannot approve", approveExeat(&r, 1, GATE, now) == NOT_YOURS);
    check("it waits for Student Affairs", countPending(&r, AFFAIRS) == 1 && countPending(&r, WARDEN2) == 0);
    check("a pending request cannot leave", letOut(&r, 1, GATE, at("08/01/2027 14:00")) == NOT_USABLE);
    check("a refusal needs a reason", refuseExeat(&r, 1, AFFAIRS, "") == WHY_MISSING);
    check("an unknown request", approveExeat(&r, 99, AFFAIRS, now) == NOT_YOURS);

    check("approval works", approveExeat(&r, 1, AFFAIRS, now) == ALLOWED);
    check("approval cannot happen twice", approveExeat(&r, 1, AFFAIRS, now) == NOT_YOURS);
    check("the guardian is told", r.noticeCount == 1 && strstr(r.notices[0].text, "back by 10/01/2027 18:00") != NULL);
    check("the message has no PIN", strstr(r.notices[0].text, mine->pin) == NULL);
    check("the PIN has 6 digits", strlen(mine->pin) == 6 && strspn(mine->pin, "0123456789") == 6);
    check("the PIN finds the pass", findByPin(&r, mine->pin) == 0);
    strcpy(pin, mine->pin);

    check("cannot return before leaving", letIn(&r, 1, GATE, at("08/01/2027 14:00")) == NOT_USABLE);
    check("cannot leave a day early", letOut(&r, 1, GATE, at("07/01/2027 14:00")) == NOT_TODAY);
    check("cannot leave a day late", letOut(&r, 1, GATE, at("09/01/2027 08:00")) == NOT_TODAY);
    check("can leave on the leaving date", letOut(&r, 1, GATE, at("08/01/2027 14:32")) == ALLOWED);
    check("the officer is recorded", strcmp(mine->letOutBy, "SEC01") == 0);
    check("the PIN cannot let a second person out", letOut(&r, 1, GATE, at("08/01/2027 14:40")) == NOT_USABLE);
    check("one student is out", countOut(&r, "") == 1 && countOut(&r, "Hall 2") == 1 && countOut(&r, "Hall 1") == 0);
    check("a used pass cannot be cancelled", cancelExeat(&r, AISHA, 1, now) == NOTHING_TO_CANCEL);

    check("the next change is one minute after the return time", nextChange(&r) == at("10/01/2027 18:01"));
    check("not overdue at the return time", updateStatuses(&r, at("10/01/2027 18:00")) == 0);
    check("overdue one minute later", updateStatuses(&r, at("10/01/2027 18:01")) == 1);
    check("the status is Overdue", mine->status == ST_OVERDUE);
    check("the guardian is told only once", updateStatuses(&r, at("10/01/2027 19:00")) == 0);
    check("a lost PIN can be replaced by the matric number", findByMatric(&r, AISHA->matric) == 0);
    check("a late student can still come in", letIn(&r, 1, GATE, at("10/01/2027 21:30")) == ALLOWED);
    check("the status is Returned late", mine->status == ST_RETURNED_LATE);
    check("3.5 hours late", hoursLate(mine, at("20/01/2027 00:00")) == 3.5);
    check("the student goes on hold", AISHA->disciplinaryHold == 1);
    check("the PIN is dead after the return", findByPin(&r, pin) == -1);
    check("four messages in all", r.noticeCount == 4);

    setHold(&r, AISHA->matric, 0, 0);
    e = wanted(HOME, "22/01/2027 14:00", "24/01/2027 18:00");
    check("a second home exeat in one month is refused",
          checkEligibility(&r, AISHA, &e, at("12/01/2027 09:00")) == HOME_LIMIT);
    e = wanted(HOME, "05/02/2027 14:00", "07/02/2027 18:00");
    check("the next month is allowed", checkEligibility(&r, AISHA, &e, at("12/01/2027 09:00")) == ALLOWED);
}

static void testDayExeat(void)
{
    time_t now = at("04/01/2027 09:00");
    Exeat  e = wanted(DAY, "04/01/2027 10:00", "04/01/2027 18:00");
    int    id = 0;

    startAgain();
    e.reason[0] = '\0';
    check("a request needs a reason", applyForExeat(&r, AISHA, &e, now, &id) == MISSING);
    strcpy(e.reason, "Buy textbooks");
    applyForExeat(&r, AISHA, &e, now, &id);
    check("the warden of another hall cannot decide", canDecide(&r, &r.exeats[0], WARDEN1) == 0);
    check("the student's own warden can", canDecide(&r, &r.exeats[0], WARDEN2) == 1);
    check("Student Affairs does not, while there is a warden", canDecide(&r, &r.exeats[0], AFFAIRS) == 0);
    check("the warden is removed", removeStaff(&r, "W02") == ALLOWED);
    check("without a warden, Student Affairs decides", canDecide(&r, &r.exeats[0], &r.staff[1]) == 1);

    check("a refusal is saved", refuseExeat(&r, 1, &r.staff[1], "Hall inspection") == ALLOWED);
    check("the reason is kept", strcmp(r.exeats[0].note, "Hall inspection") == 0);
    check("a refused student can apply again", applyForExeat(&r, AISHA, &e, now, &id) == ALLOWED && id == 2);
    check("another student cannot cancel it", cancelExeat(&r, TUNDE, 2, now) == NOTHING_TO_CANCEL);
    check("the student can cancel it", cancelExeat(&r, AISHA, 2, now) == ALLOWED);
    check("the guardian is not told about an unanswered request", r.noticeCount == 0);

    applyForExeat(&r, AISHA, &e, now, &id);
    approveExeat(&r, 3, &r.staff[1], now);
    check("an approved pass can be cancelled", cancelExeat(&r, AISHA, 3, now) == ALLOWED);
    check("now the guardian is told", r.noticeCount == 2 && strstr(r.notices[1].text, "cancelled") != NULL);
}

static void testMoreTime(void)
{
    time_t now = at("04/01/2027 09:00");
    Exeat  e = wanted(DAY, "04/01/2027 10:00", "04/01/2027 18:00");
    int    id = 0;

    startAgain();
    applyForExeat(&r, AISHA, &e, now, &id);
    check("no extra time before leaving", askForMoreTime(&r, AISHA, 1, at("04/01/2027 20:00"), "Traffic", now) == NOT_OUT);
    approveExeat(&r, 1, WARDEN2, now);
    letOut(&r, 1, GATE, at("04/01/2027 10:05"));
    check("an earlier time is refused", askForMoreTime(&r, AISHA, 1, at("04/01/2027 17:00"), "Traffic", now) == NOT_LATER);
    check("a reason is needed", askForMoreTime(&r, AISHA, 1, at("04/01/2027 20:00"), "", now) == MISSING);
    check("somebody else's trip", askForMoreTime(&r, TUNDE, 1, at("04/01/2027 20:00"), "Traffic", now) == NOT_OUT);
    check("a later time is sent", askForMoreTime(&r, AISHA, 1, at("04/01/2027 20:00"), "Traffic", now) == ALLOWED);
    check("it waits for the warden", countPending(&r, WARDEN2) == 1 && countPending(&r, AFFAIRS) == 0);
    updateStatuses(&r, at("04/01/2027 18:01"));
    check("asking does not stop the clock", r.exeats[0].status == ST_OVERDUE);
    check("another warden cannot agree", decideMoreTime(&r, 1, WARDEN1, 1, now) == NOT_YOURS);
    check("the warden agrees", decideMoreTime(&r, 1, WARDEN2, 1, at("04/01/2027 18:10")) == ALLOWED);
    check("the student is no longer overdue", r.exeats[0].status == ST_OUT && r.exeats[0].returnBy == at("04/01/2027 20:00"));
    check("the guardian is told the new time", strstr(r.notices[r.noticeCount - 1].text, "20:00") != NULL);
    askForMoreTime(&r, AISHA, 1, at("04/01/2027 23:00"), "More traffic", at("04/01/2027 19:00"));
    check("the warden can refuse", decideMoreTime(&r, 1, WARDEN2, 0, at("04/01/2027 19:05")) == ALLOWED);
    check("the time stays the same", r.exeats[0].returnBy == at("04/01/2027 20:00") && r.exeats[0].moreTime == 0);
    letIn(&r, 1, GATE, at("04/01/2027 19:55"));
    check("back before the new time is on time", r.exeats[0].status == ST_RETURNED && AISHA->disciplinaryHold == 0);
}

static void testExpiry(void)
{
    time_t now = at("04/01/2027 09:00");
    Exeat  day = wanted(DAY, "15/01/2027 10:00", "15/01/2027 18:00");
    Exeat  trip = wanted(EMERGENCY, "15/01/2027 10:00", "17/01/2027 18:00");
    int    id = 0;

    startAgain();
    applyForExeat(&r, AISHA, &day, now, &id);
    approveExeat(&r, 1, WARDEN2, now);
    applyForExeat(&r, TUNDE, &trip, now, &id);
    updateStatuses(&r, at("15/01/2027 18:00"));
    check("a day pass works until its return time", r.exeats[0].status == ST_APPROVED);
    updateStatuses(&r, at("15/01/2027 18:01"));
    check("then it expires", r.exeats[0].status == ST_EXPIRED);
    check("the guardian is told", strstr(r.notices[r.noticeCount - 1].text, "expired") != NULL);
    check("the other request is still open", r.exeats[1].status == ST_PENDING);
    check("it closes at midnight", nextChange(&r) == at("16/01/2027 00:00"));
    updateStatuses(&r, at("16/01/2027 00:00"));
    check("an unanswered request expires", r.exeats[1].status == ST_EXPIRED);
    check("nothing is left to change", nextChange(&r) == 0);
    check("a used PIN is refused", findByPin(&r, r.exeats[0].pin) == -1);
}

static void testPeople(void)
{
    Student s;
    Staff   who;
    Exeat   e = wanted(DAY, "04/01/2027 10:00", "04/01/2027 18:00");
    time_t  now = at("04/01/2027 09:00");
    int     position = -1;
    int     id = 0;

    startAgain();
    check("a good phone number", validPhone("08000000101") == 1);
    check("a short phone number", validPhone("0800000") == 0);
    check("letters in a phone number", validPhone("0800000010A") == 0);
    check("a good email address", validEmail("mrs.bello@example.com") == 1);
    check("no email address is fine", validEmail("") == 1);
    check("no @", validEmail("mrs.bello.example.com") == 0);
    check("two addresses", validEmail("a@example.com,b@example.com") == 0);
    check("nothing before the @", validEmail("@example.com") == 0);
    check("no dot after the @", validEmail("a@example") == 0);

    memset(&s, 0, sizeof s);
    strcpy(s.matric, "CSC/25/0200");
    strcpy(s.name, "Fatima Bala");
    strcpy(s.hall, "Hall 2");
    strcpy(s.guardianName, "Mrs Bala");
    check("a phone number is needed", addStudent(&r, &s, "longenough") == MISSING);
    strcpy(s.guardianPhone, "08000000200");
    check("a short password is refused", addStudent(&r, &s, "short") == PASSWORD_LENGTH && r.studentCount == 8);
    check("a student is added", addStudent(&r, &s, "longenough") == ALLOWED && r.studentCount == 9);
    check("the same number twice is refused", addStudent(&r, &s, "longenough") == TAKEN);
    check("the new student can log in", checkLogin(&r, "CSC/25/0200", "longenough", &position) == ROLE_STUDENT && position == 8);
    strcpy(s.matric, "bad id");
    check("a space in a matric number is refused", addStudent(&r, &s, "longenough") == BAD_ID);

    strcpy(s.matric, "CSC/25/0200");
    strcpy(s.guardianPhone, "08000000201");
    strcpy(s.guardianEmail, "bala@example.com");
    check("a guardian is changed", editStudent(&r, &s) == ALLOWED && strcmp(r.students[8].guardianPhone, "08000000201") == 0);
    check("the password stays", checkLogin(&r, "CSC/25/0200", "longenough", &position) == ROLE_STUDENT);
    applyForExeat(&r, &r.students[8], &e, now, &id);
    check("a student with an open exeat stays", removeStudent(&r, "CSC/25/0200") == NOT_FINISHED);
    cancelExeat(&r, &r.students[8], id, now);
    check("then the student can be removed", removeStudent(&r, "CSC/25/0200") == ALLOWED);
    check("the old exeats go too", r.studentCount == 8 && r.exeatCount == 0);

    memset(&who, 0, sizeof who);
    strcpy(who.id, "W03");
    strcpy(who.name, "Mr Audu Bako");
    who.role = ROLE_WARDEN;
    check("a warden needs a hall", addStaff(&r, &who, "longenough") == MISSING);
    strcpy(who.hall, "Hall 3");
    check("a warden is added", addStaff(&r, &who, "longenough") == ALLOWED && r.staffCount == 5);
    check("the hall now has a warden", hallHasWarden(&r, "Hall 3") == 1 && hallHasWarden(&r, "Hall 4") == 0);
    who.role = ROLE_STUDENT;
    check("a student is not staff", addStaff(&r, &who, "longenough") == MISSING);
    check("the last Student Affairs account stays", removeStaff(&r, "SA01") == LAST_ONE);
    check("nobody has this ID", removeStaff(&r, "XYZ") == NOT_FOUND);
}

static void testPasswords(void)
{
    /* Worked out with another program, to prove that this one follows the standard. */
    const char *known = "1000:000102030405060708090a0b0c0d0e0f:"
                        "42c0d6cf055cc75b9abd51a32121bf37e37bcf18d9a4b0406ab90f628e724221";
    char first[112], second[112];
    int  position = -1;

    check("the hash follows the standard", passwordMatches(known, "Osogbo 2027!") == 1);
    check("another password does not match", passwordMatches(known, "Osogbo 2027") == 0);
    protectPassword("longenough", first, sizeof first);
    protectPassword("longenough", second, sizeof second);
    check("the password is not saved", strstr(first, "longenough") == NULL);
    check("the same password is saved in two different ways", strcmp(first, second) != 0);
    check("both still match", passwordMatches(first, "longenough") && passwordMatches(second, "longenough"));
    check("an empty record never matches", passwordMatches("", "") == 0);
    check("a damaged record never matches", passwordMatches("1000:00:00", "longenough") == 0);

    startAgain();
    check("a student logs in", checkLogin(&r, "CSC/24/0101", SAMPLE_PASSWORD, &position) == ROLE_STUDENT && position == 0);
    check("security logs in", checkLogin(&r, "SEC01", SAMPLE_PASSWORD, &position) == ROLE_SECURITY && position == 3);
    check("a wrong password is refused", checkLogin(&r, "SEC01", "practice12", &position) == ROLE_NONE);
    check("an unknown ID is refused", checkLogin(&r, "XYZ", SAMPLE_PASSWORD, &position) == ROLE_NONE);
    check("the old password must be right", changePassword(&r, ROLE_STUDENT, 0, "wrong", "newpassword") == WRONG_PASSWORD);
    check("the password is changed", changePassword(&r, ROLE_STUDENT, 0, SAMPLE_PASSWORD, "newpassword") == ALLOWED);
    check("the new one works", checkLogin(&r, "CSC/24/0101", "newpassword", &position) == ROLE_STUDENT);
    check("the old one does not", checkLogin(&r, "CSC/24/0101", SAMPLE_PASSWORD, &position) == ROLE_NONE);
}

static void testPins(void)
{
    char pin[7];
    int  digits[10] = { 0 };
    int  same = 0;
    int  i, j;

    startAgain();
    for (i = 0; i < 1000; i++)
    {
        makePin(&r, pin);
        same += findByPin(&r, pin) != -1;
        r.exeats[i].status = ST_APPROVED;
        strcpy(r.exeats[i].pin, pin);
        r.exeatCount++;
        for (j = 0; j < 6; j++)
        {
            digits[pin[j] - '0']++;
        }
    }
    check("1000 passes have 1000 different PINs", same == 0);
    for (i = 0, same = 0; i < 10; i++)
    {
        same += digits[i] < 450 || digits[i] > 750;
    }
    check("every digit is about as likely", same == 0);
}

static void testSaving(void)
{
    static Records copy;
    char  *csv = (char *)&copy;             /* a big enough place to write in */
    time_t now = at("04/01/2027 09:00");

    loadSample(&r, now);
    updateStatuses(&r, now);
    check("the sample has one overdue student", countStatus(&r, ST_OVERDUE) == 1);
    check("the sample has two students out", countOut(&r, "") == 2);
    strcpy(r.students[0].name, "Ol\xC3\xA1y\xE1\xBB\x8D Bello");

    check("everything is saved", saveAll(&r) == 1);
    check("everything is loaded", loadAll(&copy) == 1);
    check("nothing has changed", memcmp(&r, &copy, sizeof r) == 0);
    check("75% on time", onTimeRate(&r) == 75.0f);

    check("the report is written", writeCsv(&r, csv, 100000) > 0);
    check("it has the titles", strncmp(csv, "\"No.\",\"Matric no.\"", 18) == 0);
    check("it is refused if it does not fit", writeCsv(&r, csv, 500) == 0);
    strcpy(r.exeats[0].destination, "=1+1");
    strcpy(r.exeats[0].reason, "a \"quoted\" word");
    writeCsv(&r, csv, 100000);
    check("a formula is made harmless", strstr(csv, "\"'=1+1\"") != NULL);
    check("quotes are doubled", strstr(csv, "\"a \"\"quoted\"\" word\"") != NULL);
    loadAll(&copy);

    writeFile("exeats.txt", "1|CSC/24/0101|Day|x\n");
    check("a damaged file is noticed", loadAll(&copy) == -1);
    writeFile("exeats.txt", "");
    check("an empty list is fine", loadAll(&copy) == 1 && copy.exeatCount == 0);
    writeFile("staff.txt", "SA01|Mrs Kemi Adebayo|x|Student Affairs|\r\nW01|Mr Hassan|x|Warden|Hall 1\r\n");
    check("a file from Windows Notepad is read", loadAll(&copy) == 1 && copy.staffCount == 2 && copy.staff[0].hall[0] == '\0');
}

/* Starts the sample at many different times of a year. It must always be believable. */
static void testSampleAllYear(void)
{
    time_t now = at("01/01/2027 00:00");
    int    wrong = 0;
    int    i;

    for (i = 0; i < 40; i++)
    {
        loadSample(&r, now);
        updateStatuses(&r, now);
        wrong += countStatus(&r, ST_OVERDUE) != 1 || countStatus(&r, ST_OUT) != 1 ||
                 countStatus(&r, ST_PENDING) != 2;
        now += 217 * 3600;                  /* nine days later, at another hour */
    }
    check("the sample works all year", wrong == 0);
}

int main(void)
{
    setDataFolder("tests/data");            /* never touch the real data */
    if (!folderWorks())
    {
        printf("Run this program from the main folder of the project.\n");
        return 1;
    }

    testDates();
    testText();
    testEligibility();
    testClosedDates();
    testOneTrip();
    testDayExeat();
    testMoreTime();
    testExpiry();
    testPeople();
    testPasswords();
    testPins();
    testSaving();
    testSampleAllYear();

    printf("\n%d checks passed, %d failed.\n", passed, failed);
    return failed != 0;
}
