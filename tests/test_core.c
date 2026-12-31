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
#include "../core/journey.h"
#include "../core/notify.h"
#include "../core/platform.h"
#include "../core/pretend.h"
#include "../core/records.h"
#include "../core/reports.h"
#include "../core/requests.h"
#include "../core/rules.h"
#include "../core/sample.h"
#include "../core/status.h"
#include "../core/storage.h"
#include "../core/text.h"
#include "../core/tracking.h"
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
    strcpy(e.town, "Ibadan");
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

/* The hostel approves a request of somebody from Hall 2, and then Student Affairs does. */
static int bothApprove(int id, time_t now)
{
    return approveExeat(&r, id, WARDEN2, now) == ALLOWED && approveExeat(&r, id, AFFAIRS, now) == ALLOWED;
}

/* Returns 1 if the newest message to a guardian contains a text. */
static int lastMessageSays(const char *text)
{
    return r.noticeCount > 0 && strstr(r.notices[r.noticeCount - 1].text, text) != NULL;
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

    e = wanted(DAY, "04/01/2027 10:00", "04/01/2027 18:00");
    strcpy(e.town, "Abuja");
    check("nobody can go to Abuja and back in a day", checkEligibility(&r, AISHA, &e, now) == TOO_FAR);
    e.type = EMERGENCY;
    check("an emergency can be anywhere", checkEligibility(&r, AISHA, &e, now) == ALLOWED);
    e = wanted(DAY, "04/01/2027 10:00", "04/01/2027 14:42");
    strcpy(e.town, "Ilorin");
    check("2 hours 21 minutes there and back is just enough", checkEligibility(&r, AISHA, &e, now) == ALLOWED);
    e.returnBy -= 60;
    check("one minute less is not", checkEligibility(&r, AISHA, &e, now) == TOO_FAR);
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
    Step   steps[PLACES];
    char   pin[7];
    int    id = 0;

    startAgain();
    check("the request is sent", applyForExeat(&r, AISHA, &e, now, &id) == ALLOWED && id == 1);
    check("it is pending", mine->status == ST_PENDING && mine->pin[0] == '\0');
    check("the guardian is told at once", r.noticeCount == 1 && lastMessageSays("Aisha Bello has asked for an exeat: Home, to Ibadan. Leaves 08/01/2027 14:00"));
    check("only one open exeat", applyForExeat(&r, AISHA, &e, now, &id) == OPEN_EXEAT && r.noticeCount == 1);

    check("the hostel is first", whoseTurn(&r, mine) == ROLE_WARDEN && countPending(&r, WARDEN2) == 1);
    check("not the warden of another hall", approveExeat(&r, 1, WARDEN1, now) == NOT_YOURS && countPending(&r, WARDEN1) == 0);
    check("not Student Affairs", approveExeat(&r, 1, AFFAIRS, now) == NOT_YOURS && refuseExeat(&r, 1, AFFAIRS, "No", now) == NOT_YOURS);
    check("security cannot approve", approveExeat(&r, 1, GATE, now) == NOT_YOURS);
    check("a pending request cannot leave", letOut(&r, 1, GATE, at("08/01/2027 14:00")) == NOT_USABLE);
    check("and the gate is told why", whyNoPass(&r, AISHA->matric) == NOT_APPROVED && whyNoPass(&r, TUNDE->matric) == NOT_USABLE);
    check("the hostel approves", approveExeat(&r, 1, WARDEN2, now) == ALLOWED);
    check("that is not a pass yet", mine->status == ST_PENDING && mine->pin[0] == '\0' && r.noticeCount == 1);
    check("nor a way out", letOut(&r, 1, GATE, at("08/01/2027 14:00")) == NOT_USABLE && whyNoPass(&r, AISHA->matric) == NOT_APPROVED);
    check("the hostel cannot approve twice", approveExeat(&r, 1, WARDEN2, now) == NOT_YOURS);

    check("Student Affairs is second", countPending(&r, AFFAIRS) == 1 && countPending(&r, WARDEN2) == 0);
    readSteps(&r, mine, steps);
    check("one step is done, one waits, one is later", steps[PL_HOSTEL].state == SP_DONE && steps[PL_AFFAIRS].state == SP_WAITS &&
          steps[PL_GATE].state == SP_LATER);
    check("it is known who and when", strcmp(steps[PL_HOSTEL].by, "W02") == 0 && steps[PL_HOSTEL].when == now);
    check("a refusal needs a reason", refuseExeat(&r, 1, AFFAIRS, "", now) == WHY_MISSING);
    check("an unknown request", approveExeat(&r, 99, AFFAIRS, now) == NOT_YOURS);
    check("Student Affairs approves", approveExeat(&r, 1, AFFAIRS, now) == ALLOWED && mine->status == ST_APPROVED);
    check("approval cannot happen twice", approveExeat(&r, 1, AFFAIRS, now) == NOT_YOURS);
    check("the guardian is told", r.noticeCount == 2 && lastMessageSays("Exeat approved") && lastMessageSays("back by 10/01/2027 18:00"));
    check("the message has no PIN", strstr(r.notices[1].text, mine->pin) == NULL);
    readSteps(&r, mine, steps);
    check("the main gate is last", whoseTurn(&r, mine) == ROLE_SECURITY && steps[PL_GATE].state == SP_WAITS && canDecide(&r, mine, GATE) == 0);
    check("the PIN has 6 digits", strlen(mine->pin) == 6 && strspn(mine->pin, "0123456789") == 6);
    check("the PIN finds the pass", findByPin(&r, mine->pin) == 0);
    strcpy(pin, mine->pin);

    check("cannot return before leaving", letIn(&r, 1, GATE, at("08/01/2027 14:00")) == NOT_USABLE);
    check("cannot leave a day early", letOut(&r, 1, GATE, at("07/01/2027 14:00")) == NOT_TODAY);
    check("cannot leave a day late", letOut(&r, 1, GATE, at("09/01/2027 08:00")) == NOT_TODAY);
    check("can leave on the leaving date", letOut(&r, 1, GATE, at("08/01/2027 14:32")) == ALLOWED);
    check("the officer is recorded", strcmp(mine->letOutBy, "SEC01") == 0);
    readSteps(&r, mine, steps);
    check("all three have agreed", steps[PL_AFFAIRS].state == SP_DONE && strcmp(steps[PL_AFFAIRS].by, "SA01") == 0 &&
          steps[PL_GATE].state == SP_DONE && steps[PL_GATE].when == at("08/01/2027 14:32") && whoseTurn(&r, mine) == ROLE_NONE);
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
    check("five messages in all", r.noticeCount == 5);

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
    strcpy(e.town, "Atlantis");
    check("a request needs a real town", applyForExeat(&r, AISHA, &e, now, &id) == NO_TOWN);
    strcpy(e.town, "osogbo");
    applyForExeat(&r, AISHA, &e, now, &id);
    check("the town gets its proper name", strcmp(r.exeats[0].town, "Osogbo") == 0);
    check("the warden of another hall cannot decide", canDecide(&r, &r.exeats[0], WARDEN1) == 0);
    check("the student's own warden can", canDecide(&r, &r.exeats[0], WARDEN2) == 1);
    check("Student Affairs has to wait for the hostel", canDecide(&r, &r.exeats[0], AFFAIRS) == 0);

    check("the hostel can refuse", refuseExeat(&r, 1, WARDEN2, "Hall inspection", now) == ALLOWED && r.exeats[0].status == ST_REFUSED);
    check("the reason is kept", strcmp(r.exeats[0].note, "Hall inspection") == 0);
    check("then Student Affairs never gets it", countPending(&r, AFFAIRS) == 0);
    check("the guardian is told who refused", lastMessageSays("The hostel did not approve it.") && !lastMessageSays("inspection"));

    check("a refused student can apply again", applyForExeat(&r, AISHA, &e, now, &id) == ALLOWED && id == 2);
    approveExeat(&r, 2, WARDEN2, now);
    check("Student Affairs can refuse after the hostel", refuseExeat(&r, 2, AFFAIRS, "No bus today", now) == ALLOWED);
    check("the guardian is told that too", lastMessageSays("Student Affairs did not approve it."));

    applyForExeat(&r, AISHA, &e, now, &id);
    check("another student cannot cancel it", cancelExeat(&r, TUNDE, 3, now) == NOTHING_TO_CANCEL);
    check("the student can cancel it", cancelExeat(&r, AISHA, 3, now) == ALLOWED);
    check("the guardian is told", r.noticeCount == 6 && lastMessageSays("Aisha Bello has cancelled the exeat"));
    applyForExeat(&r, AISHA, &e, now, &id);
    approveExeat(&r, 4, WARDEN2, now);
    check("also between the two approvals", cancelExeat(&r, AISHA, 4, now) == ALLOWED && countPending(&r, AFFAIRS) == 0);
    applyForExeat(&r, AISHA, &e, now, &id);
    check("an approved pass can be cancelled", bothApprove(5, now) && cancelExeat(&r, AISHA, 5, now) == ALLOWED);
    while (applyForExeat(&r, AISHA, &e, now, &id) == ALLOWED)
    {
        cancelExeat(&r, AISHA, id, now);
    }
    check("nobody can flood a guardian with requests", id == ASK_PER_DAY && applyForExeat(&r, AISHA, &e, now, &id) == ASKED_TOO_OFTEN);
    e = wanted(DAY, "05/01/2027 10:00", "05/01/2027 18:00");
    check("the next day is a new day", applyForExeat(&r, AISHA, &e, at("05/01/2027 07:00"), &id) == ALLOWED);

    check("the warden is removed", removeStaff(&r, "W02") == ALLOWED);
    check("without a warden, Student Affairs decides alone", canDecide(&r, &r.exeats[r.exeatCount - 1], &r.staff[1]) == 1 &&
          approveExeat(&r, id, &r.staff[1], now) == ALLOWED);
}

static void testMoreTime(void)
{
    time_t now = at("04/01/2027 09:00");
    Exeat  e = wanted(DAY, "04/01/2027 10:00", "04/01/2027 18:00");
    int    id = 0;

    startAgain();
    applyForExeat(&r, AISHA, &e, now, &id);
    check("no extra time before leaving", askForMoreTime(&r, AISHA, 1, at("04/01/2027 20:00"), "Traffic", now) == NOT_OUT);
    bothApprove(1, now);
    letOut(&r, 1, GATE, at("04/01/2027 10:05"));
    check("an earlier time is refused", askForMoreTime(&r, AISHA, 1, at("04/01/2027 17:00"), "Traffic", now) == NOT_LATER);
    check("a reason is needed", askForMoreTime(&r, AISHA, 1, at("04/01/2027 20:00"), "", now) == MISSING);
    check("somebody else's trip", askForMoreTime(&r, TUNDE, 1, at("04/01/2027 20:00"), "Traffic", now) == NOT_OUT);
    check("a later time is sent", askForMoreTime(&r, AISHA, 1, at("04/01/2027 20:00"), "Traffic", now) == ALLOWED);
    check("it waits for Student Affairs", countPending(&r, AFFAIRS) == 1 && countPending(&r, WARDEN2) == 0);
    updateStatuses(&r, at("04/01/2027 18:01"));
    check("asking does not stop the clock", r.exeats[0].status == ST_OVERDUE);
    check("the hostel cannot agree", decideMoreTime(&r, 1, WARDEN2, 1, now) == NOT_YOURS);
    check("Student Affairs agrees", decideMoreTime(&r, 1, AFFAIRS, 1, at("04/01/2027 18:10")) == ALLOWED);
    check("the student is no longer overdue", r.exeats[0].status == ST_OUT && r.exeats[0].returnBy == at("04/01/2027 20:00"));
    check("the guardian is told the new time", lastMessageSays("20:00"));
    askForMoreTime(&r, AISHA, 1, at("04/01/2027 23:00"), "More traffic", at("04/01/2027 19:00"));
    check("Student Affairs can refuse", decideMoreTime(&r, 1, AFFAIRS, 0, at("04/01/2027 19:05")) == ALLOWED);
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
    bothApprove(1, now);
    applyForExeat(&r, TUNDE, &trip, now, &id);
    approveExeat(&r, 2, WARDEN1, now);
    updateStatuses(&r, at("15/01/2027 18:00"));
    check("a day pass works until its return time", r.exeats[0].status == ST_APPROVED);
    updateStatuses(&r, at("15/01/2027 18:01"));
    check("then it expires", r.exeats[0].status == ST_EXPIRED);
    check("the guardian is told", lastMessageSays("expired"));
    check("the other request is still open", r.exeats[1].status == ST_PENDING);
    check("it closes at midnight", nextChange(&r) == at("16/01/2027 00:00"));
    updateStatuses(&r, at("16/01/2027 00:00"));
    check("a request that only the hostel approved expires", r.exeats[1].status == ST_EXPIRED);
    check("that guardian is told as well", lastMessageSays("Tunde Ojo asked for an exeat to Ibadan. It was not approved in time."));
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
    check("a short password is refused", addStudent(&r, &s, "short") == PASSWORD_LENGTH && r.studentCount == 11);
    check("a student is added", addStudent(&r, &s, "longenough") == ALLOWED && r.studentCount == 12);
    check("the same number twice is refused", addStudent(&r, &s, "longenough") == TAKEN);
    check("the new student can log in", checkLogin(&r, "CSC/25/0200", "longenough", &position) == ROLE_STUDENT && position == 11);
    strcpy(s.matric, "bad id");
    check("a space in a matric number is refused", addStudent(&r, &s, "longenough") == BAD_ID);

    strcpy(s.matric, "CSC/25/0200");
    strcpy(s.guardianPhone, "08000000201");
    strcpy(s.guardianEmail, "bala@example.com");
    check("a guardian is changed", editStudent(&r, &s) == ALLOWED && strcmp(r.students[11].guardianPhone, "08000000201") == 0);
    check("the password stays", checkLogin(&r, "CSC/25/0200", "longenough", &position) == ROLE_STUDENT);
    applyForExeat(&r, &r.students[11], &e, now, &id);
    check("a student with an open exeat stays", removeStudent(&r, "CSC/25/0200") == NOT_FINISHED);
    cancelExeat(&r, &r.students[11], id, now);
    check("then the student can be removed", removeStudent(&r, "CSC/25/0200") == ALLOWED);
    check("the old exeats go too", r.studentCount == 11 && r.exeatCount == 0);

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
    check("the sample has five students out", countOut(&r, "") == 5);
    check("the hostel and Student Affairs both have a request", countPending(&r, WARDEN1) == 1 && countPending(&r, AFFAIRS) == 2);
    check("both guardians know about it", r.noticeCount == 3 && strstr(r.notices[0].text, "Zainab Yusuf has asked") != NULL &&
          strstr(r.notices[1].text, "Daniel Okafor has asked") != NULL && r.notices[1].when == now - 3600);
    strcpy(r.students[0].name, "Ol\xC3\xA1y\xE1\xBB\x8D Bello");

    check("everything is saved", saveAll(&r) == 1);
    check("everything is loaded", loadAll(&copy) == 1);
    check("nothing has changed", memcmp(&r, &copy, sizeof r) == 0);
    check("75% on time", onTimeRate(&r) == 75.0f);

    check("the report is written, with the reasons for refusing",
          writeCsv(&r, csv, 100000) > 0 && strstr(csv, "hall inspection") != NULL);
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
    writeFile("exeats.txt", "1|CSC/24/0101|Day|Ede|Market|01/01/2027 09:00|02/01/2027 10:00|02/01/2027 17:00|"
                            "Approved|123456|W02||-|-|||-|\n");
    check("a file from before the map is read", loadAll(&copy) == 1 && copy.exeatCount == 1 && copy.exeats[0].town[0] == '\0');
    writeFile("exeats.txt", "1|CSC/24/0101|Day|Ede|Market|01/01/2027 09:00|02/01/2027 10:00|02/01/2027 17:00|"
                            "Pending||||-|-|||-||Ede|0|-|\n");
    check("a file from before the hostel approved is read", loadAll(&copy) == 1 && whoseTurn(&copy, &copy.exeats[0]) == ROLE_WARDEN);
    writeFile("exeats.txt", "");
    check("an empty list is fine", loadAll(&copy) == 1 && copy.exeatCount == 0);
    writeFile("staff.txt", "SA01|Mrs Kemi Adebayo|x|Student Affairs|\r\nW01|Mr Hassan|x|Warden|Hall 1\r\n");
    check("a file from Windows Notepad is read", loadAll(&copy) == 1 && copy.staffCount == 2 && copy.staff[0].hall[0] == '\0');
}

/* Every road in the table must lead from the school to its town without a gap. */
static void testRoads(void)
{
    const Road *road;
    const Town *town;
    int wrong = 0;
    int i, j;

    for (i = 0; i < countTowns(); i++)
    {
        town = townAt(i);
        road = roadTo(town->name);
        wrong += findTown(town->name) != town || strlen(town->steps) % 2 != 0;
        wrong += road->count > MAX_POINTS || road->stopCount > MAX_STOPS;
        wrong += strcmp(road->stops[road->stopCount - 1].name, town->name) != 0;
        wrong += kmBetween(road->points[road->count - 1].lat, road->points[road->count - 1].lng, town->lat, town->lng) > 0.01;
        for (j = 1; j < road->count; j++)
        {
            wrong += road->points[j].km <= road->points[j - 1].km || road->points[j].km - road->points[j - 1].km > 2.1;
        }
    }
    check("every road leads to its town", wrong == 0);
    check("there is a town in every state", countTowns() == 87);
    check("small letters are fine", findTown("  ilorin ") == findTown("Ilorin") && findTown("Ilorin") != NULL);
    check("an unknown town has no road", roadTo("Atlantis") == NULL && roadTo("") == NULL);

    road = roadTo("Ilorin");
    check("Ilorin is about 117 km away", road->km > 115 && road->km < 119);
    check("the road goes through four towns", road->stopCount == 6 && strcmp(road->stops[0].name, SCHOOL_NAME) == 0 &&
          strcmp(road->stops[1].name, "Osogbo") == 0 && strcmp(road->stops[4].name, "Offa") == 0);
    check("the closest point to Offa is Offa",
          nearestPoint(road, findTown("Offa")->lat, findTown("Offa")->lng) == road->stops[4].at);
    check("the road starts at the school", pointAt(road, 0).lat == SCHOOL_LAT && pointAt(road, -5).km == 0);
    check("nothing is further than the town", pointAt(road, 900).km == road->km);
    check("half way is half way", pointAt(road, 50).km > 49.99 && pointAt(road, 50).km < 50.01);
    check("79 km from Osogbo to Ibadan in a straight line",
          (int)(kmBetween(7.7710, 4.5570, 7.4035, 3.9370) + 0.5) == 79);
    check("the closest town", strcmp(nearestTown(7.75, 4.44)->name, "Ede") == 0);
}

/* Makes one place for the tests about trails. */
static Place placeAt(const char *when, double lat, double lng)
{
    Place p;

    memset(&p, 0, sizeof p);
    p.when = at(when);
    p.lat = lat;
    p.lng = lng;
    p.source = FROM_PHONE;
    return p;
}

static void testTrail(void)
{
    Trail  t, copy;
    Place  p;
    int    i;

    loadTrail(999, &t);
    check("a new trail is empty", t.count == 0);

    p = placeAt("08/01/2027 10:00", 7.7440, 4.5455);
    addPlace(&t, &p);
    p = placeAt("08/01/2027 10:10", 7.7710, 4.5570);
    addPlace(&t, &p);
    p = placeAt("08/01/2027 10:10", 7.7730, 4.5590);
    addPlace(&t, &p);
    check("one place a minute", t.count == 2 && t.places[1].lat == 7.7730);
    p = placeAt("08/01/2027 10:30", 7.7731, 4.5591);
    addPlace(&t, &p);
    p = placeAt("08/01/2027 11:30", 7.7732, 4.5590);
    addPlace(&t, &p);
    check("somebody who stays gets two places", t.count == 3 && t.places[1].when == at("08/01/2027 10:10") &&
          t.places[2].when == at("08/01/2027 11:30"));

    check("a trail is saved", saveTrail(999, &t) == 1);
    loadTrail(999, &copy);
    check("and loaded", copy.count == 3 && copy.places[2].when == t.places[2].when && copy.places[2].source == FROM_PHONE &&
          kmBetween(copy.places[2].lat, copy.places[2].lng, 7.7732, 4.5590) < 0.01);
    deleteTrail(999);
    loadTrail(999, &copy);
    check("and deleted", copy.count == 0);

    for (i = 0; i < 1000; i++)
    {
        p.when += 60;
        p.lat += 0.01;
        addPlace(&t, &p);
    }
    check("a long trail stays short", t.count > MAX_PLACES / 2 && t.count <= MAX_PLACES);
    check("it keeps the first and the last place", t.places[0].when == at("08/01/2027 10:00") &&
          t.places[t.count - 1].when == p.when);
    for (i = 1; i < t.count && t.places[i].when > t.places[i - 1].when; i++)
    {
        /* every place is later than the one before */
    }
    check("it stays in order", i == t.count);
    check("the longest trail can be saved", saveTrail(999, &t) == 1);
    loadTrail(999, &copy);
    check("and loaded again", copy.count == t.count);
    deleteTrail(999);
}

/* Puts Aisha on a trip to Ilorin and lets her out at 10:00. */
static Exeat *leaveForIlorin(void)
{
    Exeat e = wanted(DAY, "04/01/2027 10:00", "04/01/2027 18:00");
    int   id = 0;

    startAgain();
    strcpy(e.town, "Ilorin");
    applyForExeat(&r, AISHA, &e, at("04/01/2027 09:00"), &id);
    bothApprove(1, at("04/01/2027 09:05"));
    letOut(&r, 1, GATE, at("04/01/2027 10:00"));
    return &r.exeats[0];
}

static void testJourney(void)
{
    Exeat    *e = leaveForIlorin();
    Trail     t;
    Journey   j;
    StopTimes times;
    char      text[100];

    loadTrail(1, &t);
    check("the trail begins at the gate", t.count == 1 && t.places[0].source == FROM_GATE && t.places[0].when == at("04/01/2027 10:00"));
    check("there is a road", readJourney(e, &t, at("04/01/2027 10:00"), &j) == 1 && j.stage == JN_GOING);
    check("50 km take one hour", travelTime(50) == 3600);
    check("117 km take 2 hours and 21 minutes", j.arrives == at("04/01/2027 12:21"));
    check("the way back must start in time", j.leaveBy == at("04/01/2027 15:39"));
    describePlace(e, &t, &j, text, sizeof text);
    check("near the school", strcmp(text, "near Fountain University") == 0);

    notePlace(&r, e, &t, at("04/01/2027 10:40"), 7.9130, 4.6675, FROM_PHONE);
    notePlace(&r, e, &t, at("04/01/2027 11:10"), 8.0180, 4.6725, FROM_PHONE);
    notePlace(&r, e, &t, at("04/01/2027 11:15"), 8.0800, 4.7000, FROM_PHONE);
    readJourney(e, &t, at("04/01/2027 11:16"), &j);
    describePlace(e, &t, &j, text, sizeof text);
    check("between two towns", strcmp(text, "between Okuku and Offa") == 0);
    readStopTimes(e, &t, &j, 2, &times);
    check("the time in Ikirun is known", times.there == at("04/01/2027 10:40") && times.thereKnown == KN_ABOUT);
    readStopTimes(e, &t, &j, 3, &times);
    check("the time in Okuku is known", times.there == at("04/01/2027 11:10") && times.backKnown == KN_LATEST);
    readStopTimes(e, &t, &j, 4, &times);
    check("the time in Offa is expected", times.there > at("04/01/2027 11:15") && times.thereKnown == KN_EXPECTED);
    check("the guardian has only the old messages", r.noticeCount == 3);

    notePlace(&r, e, &t, at("04/01/2027 12:30"), 8.4965, 4.5420, FROM_PHONE);
    readJourney(e, &t, at("04/01/2027 12:30"), &j);
    describePlace(e, &t, &j, text, sizeof text);
    check("arrived", j.stage == JN_THERE && e->arrivedAt == at("04/01/2027 12:30") && strcmp(text, "in Ilorin") == 0);
    check("the guardian is told", r.noticeCount == 4 && lastMessageSays("Aisha Bello arrived in Ilorin at 04/01/2027 12:30."));
    check("there is time", j.tooLate == 0);
    readJourney(e, &t, at("04/01/2027 15:41"), &j);
    check("but not for ever", j.tooLate == 1);

    notePlace(&r, e, &t, at("04/01/2027 16:30"), 8.1490, 4.7205, FROM_PHONE);
    readJourney(e, &t, at("04/01/2027 16:30"), &j);
    check("on the way back", j.stage == JN_BACK && j.arrives == at("04/01/2027 17:40") && j.tooLate == 0);
    readStopTimes(e, &t, &j, 5, &times);
    check("when Ilorin was left", times.back > at("04/01/2027 12:30") && times.back < at("04/01/2027 16:30"));
    readStopTimes(e, &t, &j, 0, &times);
    check("when the school is reached", times.back == j.arrives && times.backKnown == KN_EXPECTED);
    check("told only once", r.noticeCount == 4);
    notePlace(&r, e, &t, at("04/01/2027 16:50"), 8.1330, 4.2500, FROM_PHONE);
    readJourney(e, &t, at("04/01/2027 16:50"), &j);
    describePlace(e, &t, &j, text, sizeof text);
    check("another road", strncmp(text, "near Ogbomoso, ", 15) == 0 && strstr(text, " km from the usual road") != NULL);

    saveTrail(1, &t);
    letIn(&r, 1, GATE, at("04/01/2027 17:45"));
    loadTrail(1, &t);
    readJourney(e, &t, at("04/01/2027 18:00"), &j);
    readStopTimes(e, &t, &j, 0, &times);
    check("back at school", j.stage == JN_DONE && times.back == at("04/01/2027 17:45") && times.backKnown == KN_PASSED);

    e = leaveForIlorin();
    loadTrail(1, &t);
    notePlace(&r, e, &t, at("04/01/2027 11:10"), 8.0180, 4.6725, FROM_PHONE);
    notePlace(&r, e, &t, at("04/01/2027 11:40"), 7.9130, 4.6675, FROM_PHONE);
    readJourney(e, &t, at("04/01/2027 11:40"), &j);
    readStopTimes(e, &t, &j, 5, &times);
    check("turned round before the town", j.stage == JN_BACK && times.thereKnown == KN_NOT && times.backKnown == KN_NOT);
}

static void testTracking(void)
{
    Exeat    request = wanted(DAY, "04/01/2027 10:00", "04/01/2027 18:00");
    Exeat   *e = &r.exeats[0];
    Reading  list[3];
    Trail    t;
    char     key[24];
    int      id = 0;

    startAgain();
    strcpy(request.town, "Ilesa");
    applyForExeat(&r, AISHA, &request, at("04/01/2027 09:00"), &id);
    check("a request cannot be shared", shareLocation(&r, AISHA, 1, SH_PHONE) == NOT_TRAVELLING);
    bothApprove(1, at("04/01/2027 09:05"));
    check("a pass can", shareLocation(&r, AISHA, 1, SH_PHONE) == ALLOWED && e->sharing == SH_PHONE);
    check("but only your own", shareLocation(&r, TUNDE, 1, SH_OFF) == NOT_TRAVELLING);

    memset(list, 0, sizeof list);
    list[0].when = at("04/01/2027 10:10"); list[0].lat = 7.7440; list[0].lng = 4.6200; list[0].metres = 12;
    list[1].when = at("04/01/2027 10:20"); list[1].lat = 7.7000; list[1].lng = 4.6500; list[1].metres = 9000;
    list[2].when = at("04/01/2027 10:35"); list[2].lat = 7.6280; list[2].lng = 4.7415; list[2].metres = 30;
    check("nothing is recorded before the gate", recordReadings(&r, AISHA, 1, list, 3, at("04/01/2027 09:30")) == NOT_TRAVELLING);
    check("there is no key yet", e->key[0] == '\0');

    setFollowPage("https://example.com/track");
    letOut(&r, 1, GATE, at("04/01/2027 10:00"));
    setFollowPage("");
    strcpy(key, e->key);
    check("the trip gets a key", strlen(key) == 22 && findByKey(&r, key, at("04/01/2027 10:00")) == 0);
    check("the guardian gets the address", lastMessageSays("Follow the trip: https://example.com/track#") && lastMessageSays(key));
    check("a wrong key opens nothing", findByKey(&r, "", at("04/01/2027 10:00")) == -1 &&
          findByKey(&r, "AAAAAAAAAAAAAAAAAAAAAA", at("04/01/2027 10:00")) == -1);

    check("somebody else cannot send places", recordReadings(&r, TUNDE, 1, list, 3, at("04/01/2027 10:40")) == NOT_TRAVELLING);
    check("the phone sends three places at once", recordReadings(&r, AISHA, 1, list, 3, at("04/01/2027 10:40")) == ALLOWED);
    loadTrail(1, &t);
    check("the one that is not exact is left out", t.count == 3 && t.places[2].when == at("04/01/2027 10:35"));
    check("the arrival was noticed", e->arrivedAt == at("04/01/2027 10:35"));
    check("sending again changes nothing", recordReadings(&r, AISHA, 1, list, 3, at("04/01/2027 10:41")) == ALLOWED);
    loadTrail(1, &t);
    check("still three", t.count == 3);
    check("a phone that is lost is told so", recordReadings(&r, AISHA, 1, &list[1], 1, at("04/01/2027 10:41")) == NOT_EXACT);
    list[0].when = at("04/01/2027 23:00");
    recordReadings(&r, AISHA, 1, list, 1, at("04/01/2027 10:45"));
    loadTrail(1, &t);
    check("nobody can be somewhere in the future", t.count == 3);

    check("the student can stop", shareLocation(&r, AISHA, 1, SH_OFF) == ALLOWED);
    check("then nothing is recorded", recordReadings(&r, AISHA, 1, list, 3, at("04/01/2027 10:45")) == NOT_SHARED);
    check("a place by hand must be on the road", recordByHand(&r, AISHA, 1, "Ilorin", at("04/01/2027 12:00")) == NOT_ON_ROAD);
    check("a place by hand is saved", recordByHand(&r, AISHA, 1, "Ilesa", at("04/01/2027 12:00")) == ALLOWED);
    loadTrail(1, &t);
    check("and marked", t.places[t.count - 1].source == FROM_STUDENT && t.places[t.count - 1].when == at("04/01/2027 12:00"));

    letIn(&r, 1, GATE, at("04/01/2027 17:00"));
    check("nothing is recorded after the return", recordByHand(&r, AISHA, 1, "Ilesa", at("04/01/2027 17:05")) == NOT_TRAVELLING);
    check("the guardian can look for a day", findByKey(&r, key, at("05/01/2027 16:59")) == 0);
    check("and no longer", findByKey(&r, key, at("05/01/2027 17:00")) == -1);
    check("a week later there is work to do", nextChange(&r) == at("11/01/2027 17:00"));
    check("the places are kept until then", updateStatuses(&r, at("11/01/2027 16:59")) == 0);
    check("then they are deleted", updateStatuses(&r, at("11/01/2027 17:00")) == 1 && e->key[0] == '\0' && e->arrivedAt == 0);
    loadTrail(1, &t);
    check("all of them", t.count == 0 && nextChange(&r) == 0);
    check("the exeat itself stays", e->status == ST_RETURNED && e->exitTime == at("04/01/2027 10:00"));

    leaveForIlorin();
    letIn(&r, 1, GATE, at("04/01/2027 12:00"));
    check("a student can be removed", removeStudent(&r, "CSC/24/0101") == ALLOWED);
    loadTrail(1, &t);
    check("the trail goes too", t.count == 0);
}

/* The made-up phones must arrive, stay, and be back at the gate in time. */
static void testPretending(void)
{
    Exeat  *e = leaveForIlorin();
    Trail   t;
    Journey j;

    e->sharing = SH_PRETEND;
    movePretendStudents(&r, at("04/01/2027 10:04"));
    loadTrail(1, &t);
    check("nobody moves before five minutes have passed", t.count == 1);
    movePretendStudents(&r, at("04/01/2027 11:10"));
    loadTrail(1, &t);
    readJourney(e, &t, at("04/01/2027 11:10"), &j);
    check("58 km in 70 minutes", j.stage == JN_GOING && j.km > 56 && j.km < 60);
    movePretendStudents(&r, at("04/01/2027 14:00"));
    loadTrail(1, &t);
    readJourney(e, &t, at("04/01/2027 14:00"), &j);
    check("there, and staying", j.stage == JN_THERE && j.seen == at("04/01/2027 14:00"));
    movePretendStudents(&r, at("04/01/2027 18:00"));
    loadTrail(1, &t);
    readJourney(e, &t, at("04/01/2027 18:00"), &j);
    check("at the gate again", j.stage == JN_BACK && j.km == 0 && j.seen == at("04/01/2027 18:00"));
}

/* Returns the stage of the student in the sample who is on the road to a town. */
static int stageOf(const char *town, time_t now)
{
    Trail   t;
    Journey j;
    int     i;

    for (i = 0; i < r.exeatCount; i++)
    {
        if ((r.exeats[i].status == ST_OUT || r.exeats[i].status == ST_OVERDUE) && strcmp(r.exeats[i].town, town) == 0)
        {
            loadTrail(r.exeats[i].id, &t);
            readJourney(&r.exeats[i], &t, now, &j);
            return j.stage;
        }
    }
    return 0;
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
        wrong += countStatus(&r, ST_OVERDUE) != 1 || countStatus(&r, ST_OUT) != 4 ||
                 countStatus(&r, ST_PENDING) != 2;
        wrong += stageOf("Lagos Mainland", now) != JN_BACK || stageOf("Ilorin", now) != JN_THERE ||
                 stageOf("Akure", now) != JN_GOING || stageOf("Ibadan", now) != JN_BACK;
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
    testRoads();
    testTrail();
    testJourney();
    testTracking();
    testPretending();
    testSampleAllYear();

    printf("\n%d checks passed, %d failed.\n", passed, failed);
    return failed != 0;
}
