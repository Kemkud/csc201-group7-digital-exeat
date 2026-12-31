/*
 * actions.c
 * Answers the web pages. A page sends the name of an action, such as "approve".
 * The table at the end of this file says who may use each action and which function
 * answers it. The check happens in one place, so no action can forget it.
 *
 * Each function returns a number that browsers know: 200 means it was answered,
 * 401 means log in first, 403 means not for you, 404 means there is no such action.
 */
#include <stdio.h>
#include <string.h>
#include "actions.h"
#include "form.h"
#include "json.h"
#include "map.h"
#include "practice.h"
#include "views.h"
#include "../../core/answers.h"
#include "../../core/approval.h"
#include "../../core/auth.h"
#include "../../core/dates.h"
#include "../../core/gate.h"
#include "../../core/records.h"
#include "../../core/reports.h"
#include "../../core/requests.h"
#include "../../core/rules.h"
#include "../../core/text.h"

#define STAFF_SECONDS   (12L * 3600)        /* staff log in again after 12 hours  */
#define STUDENT_SECONDS (14L * 24 * 3600)   /* students log in again after 2 weeks */

static char *newToken;              /* filled in when somebody logs in or out */
static int   isFile;                /* 1 when the answer is a file for Excel  */

/* ---- Logging in ---- */

static int doLogin(Request *q)
{
    char id[16];
    char password[LONGEST_PASSWORD * 3 + 1];
    char from[80];
    int  position;
    int  role;

    getId("id", id, sizeof id);
    getRaw("password", password, sizeof password);
    getField("from", from, sizeof from);
    if (id[0] == '\0' || password[0] == '\0')
    {
        return reply(MISSING, "");
    }
    if (mustWait(id, from, q->now))
    {
        return refuse(429, "Too many wrong passwords. Wait 10 minutes, then try again.");
    }

    role = checkLogin(q->r, id, password, &position);
    if (role == ROLE_NONE)
    {
        countWrongPassword(id, from, q->now);
        return reply(WRONG_LOGIN, "");
    }
    startSession(id, role == ROLE_STUDENT ? STUDENT_SECONDS : STAFF_SECONDS, newToken, q->now);
    return reply(ALLOWED, "Logged in.");
}

static int doLogout(Request *q)
{
    char token[TOKEN_SIZE];

    (void)q;
    getField("token", token, sizeof token);
    endSession(token);
    strcpy(newToken, "-");                  /* tells the browser to forget it */
    return reply(ALLOWED, "Logged out.");
}

/* Lets the group create the first Student Affairs account on a new website. */
static int doSetup(Request *q)
{
    char  password[LONGEST_PASSWORD * 3 + 1];
    Staff who;
    int   answer;

    if (q->r->staffCount > 0)
    {
        return refuse(403, "This website has already been set up.");
    }
    if (!getNumber("keyOk"))
    {
        return refuse(403, "That is not the set-up key.");
    }
    memset(&who, 0, sizeof who);
    getId("id", who.id, sizeof who.id);
    getField("name", who.name, sizeof who.name);
    getRaw("password", password, sizeof password);
    who.role = ROLE_AFFAIRS;
    answer = addStaff(q->r, &who, password);
    if (answer == ALLOWED)
    {
        startSession(who.id, STAFF_SECONDS, newToken, q->now);
    }
    return reply(answer, "The website is ready.");
}

/* Lets a page find out if it is still logged in. */
static int doHello(Request *q)
{
    (void)q;
    return reply(ALLOWED, "Hello.");
}

static int doPassword(Request *q)
{
    char old[LONGEST_PASSWORD * 3 + 1];
    char fresh[LONGEST_PASSWORD * 3 + 1];
    char id[16];
    int  position;
    int  answer;

    strcpy(id, q->role == ROLE_STUDENT ? q->student->matric : q->staff->id);
    position = q->role == ROLE_STUDENT ? findStudent(q->r, id) : findStaff(q->r, id);
    getRaw("old", old, sizeof old);
    getRaw("new", fresh, sizeof fresh);
    answer = changePassword(q->r, q->role, position, old, fresh);
    if (answer == ALLOWED && !isPractice())
    {
        /* Log out every other phone or computer that used the old password. */
        endSessionsOf(id);
        startSession(id, q->role == ROLE_STUDENT ? STUDENT_SECONDS : STAFF_SECONDS, newToken, q->now);
    }
    return reply(answer, "Password changed.");
}

/* ---- Students ---- */

/* Reads the exeat form into a structure. */
static void readExeat(Exeat *e)
{
    char type[16];

    memset(e, 0, sizeof *e);
    getField("type", type, sizeof type);
    getField("destination", e->destination, sizeof e->destination);
    getField("town", e->town, sizeof e->town);
    getField("reason", e->reason, sizeof e->reason);
    e->type = typeFromName(type);
    e->leaveAt = getTime("leave");
    e->returnBy = getTime("back");
}

/* Says if the dates in the form are allowed, while the student is still typing. */
static int doCheck(Request *q)
{
    Exeat wanted;

    readExeat(&wanted);
    if (wanted.type == 0 || wanted.leaveAt == 0 || wanted.returnBy == 0)
    {
        return reply(MISSING, "");
    }
    return reply(checkEligibility(q->r, q->student, &wanted, q->now), "These dates are allowed.");
}

static int doApply(Request *q)
{
    Exeat wanted;
    int   id;

    readExeat(&wanted);
    if (wanted.leaveAt == 0 || wanted.returnBy == 0)
    {
        return reply(BAD_DATES, "");
    }
    return reply(applyForExeat(q->r, q->student, &wanted, q->now, &id), "Request sent.");
}

static int doCancel(Request *q)
{
    return reply(cancelExeat(q->r, q->student, getNumber("id"), q->now), "Exeat cancelled.");
}

static int doMore(Request *q)
{
    char why[120];

    getField("why", why, sizeof why);
    return reply(askForMoreTime(q->r, q->student, getNumber("id"), getTime("back"), why, q->now),
                 "Request for more time sent.");
}

/* ---- The hostel and Student Affairs ---- */

static int doApprove(Request *q)
{
    return reply(approveExeat(q->r, getNumber("id"), q->staff, q->now),
                 q->role == ROLE_WARDEN ? "Approved. Student Affairs is next." : "Exeat approved.");
}

static int doRefuse(Request *q)
{
    char why[120];

    getField("why", why, sizeof why);
    return reply(refuseExeat(q->r, getNumber("id"), q->staff, why, q->now), "Exeat refused.");
}

static int doDecideMore(Request *q)
{
    int agreed = getNumber("agreed");

    return reply(decideMoreTime(q->r, getNumber("id"), q->staff, agreed, q->now),
                 agreed ? "More time approved." : "More time refused.");
}

/* ---- Security at the gate ---- */

/* Answers the gate, with the time that was written down. The stamp on the page shows it. */
static int replyWithTime(int answer, const char *done, time_t when)
{
    jsonOpen(NULL, '{');
    jsonYesNo("ok", answer == ALLOWED);
    jsonText("message", answer == ALLOWED ? done : answerText(answer));
    jsonNumber("when", (double)when);
    jsonClose('}');
    return 200;
}

/* Finds a pass by PIN or by matric number, and says what may be done with it. */
static int doLook(Request *q)
{
    char pin[16];
    char matric[16];
    int  i;

    getField("pin", pin, sizeof pin);
    getId("matric", matric, sizeof matric);
    if (matric[0] != '\0' && findStudent(q->r, matric) == -1)
    {
        return reply(NOT_FOUND, "");
    }
    i = matric[0] != '\0' ? findByMatric(q->r, matric) : findByPin(q->r, pin);
    if (i == -1)
    {
        return reply(matric[0] != '\0' ? whyNoPass(q->r, matric) : NOT_USABLE, "");
    }
    if (checkPass(&q->r->exeats[i], q->now) != ALLOWED)
    {
        return showPass(q, &q->r->exeats[i], "", answerText(checkPass(&q->r->exeats[i], q->now)));
    }
    return showPass(q, &q->r->exeats[i], q->r->exeats[i].status == ST_APPROVED ? "out" : "in", "");
}

static int doOut(Request *q)
{
    return replyWithTime(letOut(q->r, getNumber("id"), q->staff, q->now),
                         "Exit approved.", q->now);
}

static int doIn(Request *q)
{
    char message[120] = "Return recorded.";
    char late[24];
    int  id = getNumber("id");
    int  answer = letIn(q->r, id, q->staff, q->now);
    const Exeat *e;

    if (answer == ALLOWED)
    {
        e = &q->r->exeats[findExeat(q->r, id)];
        if (e->status == ST_RETURNED_LATE)
        {
            formatHours(hoursLate(e, q->now), late, sizeof late);
            sprintf(message, "Return recorded, %s late. The student is now on hold.", late);
        }
    }
    return replyWithTime(answer, message, q->now);
}

/* ---- Student Affairs ---- */

/* Reads the student form into a structure. */
static void readStudent(Student *s)
{
    memset(s, 0, sizeof *s);
    getId("matric", s->matric, sizeof s->matric);
    getField("name", s->name, sizeof s->name);
    getField("hall", s->hall, sizeof s->hall);
    getField("guardian", s->guardianName, sizeof s->guardianName);
    getField("phone", s->guardianPhone, sizeof s->guardianPhone);
    getField("email", s->guardianEmail, sizeof s->guardianEmail);
}

static int doAddStudent(Request *q)
{
    Student s;
    char    password[LONGEST_PASSWORD * 3 + 1];

    readStudent(&s);
    s.academicHold = getNumber("academic") != 0;
    s.disciplinaryHold = getNumber("disciplinary") != 0;
    getRaw("password", password, sizeof password);
    return reply(addStudent(q->r, &s, password), "Student added.");
}

static int doEditStudent(Request *q)
{
    Student s;
    int     answer;

    readStudent(&s);
    answer = editStudent(q->r, &s);
    if (answer == ALLOWED)
    {
        answer = setHold(q->r, s.matric, getNumber("academic"), getNumber("disciplinary"));
    }
    return reply(answer, "Student saved.");
}

static int doRemoveStudent(Request *q)
{
    char matric[16];
    int  answer;

    getId("matric", matric, sizeof matric);
    answer = removeStudent(q->r, matric);
    if (answer == ALLOWED)
    {
        endSessionsOf(matric);
    }
    return reply(answer, "Student removed.");
}

static int doAddStaff(Request *q)
{
    Staff who;
    char  role[24];
    char  password[LONGEST_PASSWORD * 3 + 1];

    memset(&who, 0, sizeof who);
    getId("id", who.id, sizeof who.id);
    getField("name", who.name, sizeof who.name);
    getField("role", role, sizeof role);
    who.role = roleFromName(role);
    if (who.role == ROLE_WARDEN)
    {
        getField("hall", who.hall, sizeof who.hall);
    }
    getRaw("password", password, sizeof password);
    return reply(addStaff(q->r, &who, password), "Staff member added.");
}

static int doRemoveStaff(Request *q)
{
    char id[16];
    int  answer;

    getId("id", id, sizeof id);
    answer = removeStaff(q->r, id);
    if (answer == ALLOWED)
    {
        endSessionsOf(id);
    }
    return reply(answer, "Staff member removed.");
}

/* For a forgotten password: gives a student or staff member a new one. */
static int doResetPassword(Request *q)
{
    char id[16];
    char password[LONGEST_PASSWORD * 3 + 1];
    int  answer;

    getId("id", id, sizeof id);
    getRaw("password", password, sizeof password);
    answer = setPassword(q->r, id, password);
    if (answer == ALLOWED)
    {
        endSessionsOf(id);
    }
    return reply(answer, "New password saved.");
}

static int doAddClosed(Request *q)
{
    ClosedDate dates;

    getField("name", dates.name, sizeof dates.name);
    dates.from = getTime("start");
    dates.to = getTime("end");
    return reply(addClosed(q->r, &dates), "Closed dates added.");
}

static int doRemoveClosed(Request *q)
{
    return reply(removeClosed(q->r, getNumber("place")), "Closed dates removed.");
}

/* Sends every exeat as a file that Excel can open. */
static int doReport(Request *q)
{
    int   room;
    char *place = jsonPlace(&room);

    if (writeCsv(q->r, place, room) == 0)
    {
        return refuse(500, "The report is too long.");
    }
    isFile = 1;
    return 200;
}

/* ---- The table ---- */

typedef struct {
    const char *name;               /* what the page asks for                      */
    const char *who;                /* who may ask, see mayAsk()                   */
    int       (*answer)(Request *); /* the function that answers                   */
} Action;

static const Action actions[] = {
    { "login",         "-",    doLogin },
    { "logout",        "-",    doLogout },
    { "setup",         "-",    doSetup },

    { "hello",         "SWAG", doHello },
    { "home",          "SWAG", showHome },
    { "password",      "SWAG", doPassword },

    { "towns",         "-",    showTowns },
    { "road",          "-",    showRoad },
    { "track",         "-",    showTrack },

    { "check",         "S",    doCheck },
    { "apply",         "S",    doApply },
    { "cancel",        "S",    doCancel },
    { "more",          "S",    doMore },
    { "share",         "S",    doShare },
    { "where",         "S",    doWhere },
    { "checkin",       "S",    doCheckIn },

    { "approve",       "WA",   doApprove },
    { "refuse",        "WA",   doRefuse },
    { "decidemore",    "A",    doDecideMore },

    { "look",          "G",    doLook },
    { "out",           "G",    doOut },
    { "in",            "G",    doIn },

    { "journeys",      "A",    showJourneys },
    { "journey",       "A",    showJourney },
    { "students",      "A",    showStudents },
    { "staff",         "A",    showStaff },
    { "messages",      "A",    showMessages },
    { "history",       "A",    showHistory },
    { "report",        "A",    doReport },
    { "addstudent",    "A",    doAddStudent },
    { "editstudent",   "A",    doEditStudent },
    { "removestudent", "A",    doRemoveStudent },
    { "addstaff",      "A",    doAddStaff },
    { "removestaff",   "A",    doRemoveStaff },
    { "resetpassword", "A",    doResetPassword },
    { "addclosed",     "A",    doAddClosed },
    { "removeclosed",  "A",    doRemoveClosed },

    { "people",        "P",    showPeople },
    { "clock",         "P",    doClock },
    { "travel",        "P",    doTravel },
    { "inbox",         "P",    showInbox },
    { "again",         "P",    doAgain },
    { "qr",            "P",    doQr }
};

/*
 * Returns 1 if somebody with this role may use an action.
 * The letters stand for S student, W warden, A Student Affairs and G gate.
 * A - means anybody, even before logging in. P means anybody in a practice copy.
 */
static int mayAsk(const Action *action, int role)
{
    const char letters[] = { ' ', 'S', 'W', 'A', 'G' };

    if (action->who[0] == '-')
    {
        return 1;
    }
    if (action->who[0] == 'P')
    {
        return isPractice();
    }
    return role != ROLE_NONE && strchr(action->who, letters[role]) != NULL;
}

/* Finds out who is asking and fills in the request. */
static void findOutWho(Request *q)
{
    char token[TOKEN_SIZE];
    char id[16] = "";
    int  i;

    if (isPractice())
    {
        getId("as", id, sizeof id);             /* in a practice copy you just choose */
    }
    else
    {
        getField("token", token, sizeof token);
        findSession(token, id, q->now);
    }

    i = findStudent(q->r, id);
    if (i != -1)
    {
        q->role = ROLE_STUDENT;
        q->student = &q->r->students[i];
        return;
    }
    i = findStaff(q->r, id);
    if (i != -1)
    {
        q->role = q->r->staff[i].role;
        q->staff = &q->r->staff[i];
    }
}

/*
 * Answers one request from a web page. The page's text must be in form.c already.
 * token: gets a new token when somebody logs in, or "-" when somebody logs out.
 */
int answerForm(Records *r, char token[TOKEN_SIZE])
{
    Request q;
    char    name[24];
    int     count = (int)(sizeof actions / sizeof actions[0]);
    int     i;

    memset(&q, 0, sizeof q);
    q.r = r;
    q.now = timeNow();
    newToken = token;
    newToken[0] = '\0';
    isFile = 0;

    findOutWho(&q);
    getField("action", name, sizeof name);
    for (i = 0; i < count; i++)
    {
        if (strcmp(actions[i].name, name) != 0)
        {
            continue;
        }
        if (mayAsk(&actions[i], q.role))
        {
            return actions[i].answer(&q);
        }
        if (q.role != ROLE_NONE)
        {
            return refuse(403, "This is not for your account.");
        }
        jsonOpen(NULL, '{');
        jsonYesNo("ok", 0);
        jsonText("message", "Log in first.");
        jsonYesNo("empty", r->staffCount == 0);     /* 1 when nobody has set up the site */
        jsonClose('}');
        return 401;
    }
    return refuse(404, "There is no such action.");
}

/* Returns 1 if the last answer was a file and not JSON. */
int answerIsFile(void)
{
    return isFile;
}
