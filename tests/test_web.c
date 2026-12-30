/*
 * test_web.c
 * Tests the online part without a browser. It sends the same texts that the web
 * pages send, and checks the answers. The files are kept in memory here, so the
 * tests also play the part of the computer that hosts the website.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/dates.h"
#include "../core/storage.h"
#include "../web/c/server.h"

static int passed = 0;
static int failed = 0;

/* ---- The host: files in memory ---- */

typedef struct {
    char  name[24];
    char *text;
} File;

static File files[10];
static int  fileCount = 0;

int  hostRead(const char *name, char *out, int size);
int  hostWrite(const char *name, const char *text);
void hostRandom(unsigned char *out, int count);

static File *findFile(const char *name)
{
    int i;

    for (i = 0; i < fileCount; i++)
    {
        if (strcmp(files[i].name, name) == 0)
        {
            return &files[i];
        }
    }
    return NULL;
}

int hostRead(const char *name, char *out, int size)
{
    File *file = findFile(name);

    if (file == NULL)
    {
        return -1;
    }
    snprintf(out, (size_t)size, "%s", file->text);
    return (int)strlen(out);
}

int hostWrite(const char *name, const char *text)
{
    File *file = findFile(name);

    if (file == NULL)
    {
        file = &files[fileCount];
        fileCount++;
        strcpy(file->name, name);
        file->text = NULL;
    }
    free(file->text);
    file->text = malloc(strlen(text) + 1);
    strcpy(file->text, text);
    return 1;
}

void hostRandom(unsigned char *out, int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        out[i] = (unsigned char)(rand() >> 4);
    }
}

static void removeFiles(void)
{
    while (fileCount > 0)
    {
        fileCount--;
        free(files[fileCount].text);
    }
}

/* ---- Small helpers ---- */

static void check(const char *what, int correct)
{
    if (correct)
    {
        passed++;
    }
    else
    {
        failed++;
        printf("FAILED: %s\n        %.300s\n", what, outputPlace());
    }
}

/* Sends one request and returns the number that the browser gets. */
static int ask(const char *form)
{
    snprintf(inputPlace(), (size_t)inputSize(), "%s", form);
    return answerRequest();
}

/* Sends one request as somebody in a practice copy. */
static int askAs(const char *who, const char *form)
{
    static char full[4000];

    snprintf(full, sizeof full, "as=%s&%s", who, form);
    return ask(full);
}

/* Returns 1 if the last answer contains a text. */
static int says(const char *text)
{
    return strstr(outputPlace(), text) != NULL;
}

static int isDone(void)
{
    return strncmp(outputPlace(), "{\"ok\":true", 10) == 0;
}

/* Writes a date and time some days from now, the way a web page sends it. */
static const char *day(int days, const char *hour)
{
    static char texts[4][32];
    static int  turn = 0;
    char  *out = texts[turn++ % 4];
    char   date[20];

    formatDateTime(timeNow() + days * 86400, date, sizeof date);
    snprintf(out, sizeof texts[0], "%.10s+%s", date, hour);
    return out;
}

/* Finds the PIN in the student's last answer. */
static void findPin(char pin[7])
{
    const char *place = strstr(outputPlace(), "\"pin\":\"");

    strcpy(pin, "000000");
    if (place != NULL)
    {
        memcpy(pin, place + 7, 6);
    }
}

#define STUDENT "CSC/24/0101"
#define WARDEN  "W02"
#define AFFAIRS "SA01"
#define GATE    "SEC01"

/* ---- A practice copy ---- */

static void testPractice(void)
{
    char form[400];
    char pin[7];

    removeFiles();
    check("a practice copy starts", startWebsite(1) == 1);
    check("people can be listed", ask("action=people") == 200 && says("Aisha Bello") && says("On hold"));
    check("nobody is chosen yet", ask("action=home") == 401);
    check("a student's page", askAs(STUDENT, "action=home") == 200 && says("\"role\":\"Student\"") && says("Mrs Folake Adeyemi"));
    check("the guardian's phone is partly hidden", says("0800****101") && !says("08000000101"));

    /* Move to the morning, so the same day still has room for a trip. */
    while (strcmp(day(0, "x") + 11, "x") != 0 || (timeNow() + 3600) % 86400 / 3600 != 8)
    {
        ask("action=clock&hours=1");
    }

    snprintf(form, sizeof form, "action=apply&type=Day&destination=Osogbo+town&reason=Buy+%%22C%%22+textbooks&leave=%s&back=%s",
             day(0, "09%3A00"), day(0, "17%3A00"));
    check("a student cannot be a warden", askAs(STUDENT, "action=approve&id=8") == 403);
    check("the request is sent", askAs(STUDENT, form) == 200 && isDone());
    check("only one at a time", askAs(STUDENT, form) == 200 && !isDone() && says("not finished"));
    check("a student on hold is blocked", askAs("CSC/24/0102", form) == 200 && says("disciplinary hold"));
    check("quotes survive", askAs(STUDENT, "action=home") == 200 && says("Buy \\\"C\\\" textbooks"));
    check("no PIN before approval", !says("\"pin\""));

    check("the wrong warden cannot approve", askAs("W01", "action=approve&id=10") == 200 && !isDone());
    check("the warden sees it", askAs(WARDEN, "action=home") == 200 && says("\"waiting\":[{\"id\":10"));
    check("the warden approves", askAs(WARDEN, "action=approve&id=10") == 200 && isDone());
    check("the warden never sees the PIN", askAs(WARDEN, "action=home") == 200 && !says("\"pin\""));
    askAs(STUDENT, "action=home");
    findPin(pin);
    check("the student gets a PIN and a QR code", strcmp(pin, "000000") != 0 && says("\"qr\":\"1111111"));
    askAs(AFFAIRS, "action=messages");
    check("the guardian is told", says("Exeat approved for Aisha Bello") && says("\"delivery\":\"Saved\""));

    snprintf(form, sizeof form, "action=look&pin=%s", pin);
    check("a student cannot use the gate", askAs(STUDENT, form) == 403);
    check("the gate finds the pass", askAs(GATE, form) == 200 && says("\"can\":\"out\"") && says("Aisha Bello"));
    check("the gate does not see the guardian", !says("Mrs Bello"));
    check("the exit is recorded", askAs(GATE, "action=out&id=10") == 200 && isDone());
    check("not twice", askAs(GATE, "action=out&id=10") == 200 && !isDone());
    check("the PIN now lets the student in", askAs(GATE, form) == 200 && says("\"can\":\"in\""));

    snprintf(form, sizeof form, "action=more&id=10&back=%s&why=Traffic", day(0, "19%3A00"));
    check("the student asks for more time", askAs(STUDENT, form) == 200 && isDone());
    check("the warden sees that", askAs(WARDEN, "action=home") == 200 && says("\"more\":[{\"id\":10"));
    check("the warden agrees", askAs(WARDEN, "action=decidemore&id=10&agreed=1") == 200 && isDone());

    ask("action=clock&hours=24");
    check("the student becomes overdue without help", askAs(STUDENT, "action=home") == 200 && says("\"status\":\"Overdue\""));
    check("the return is recorded as late", askAs(GATE, "action=in&id=10") == 200 && isDone() && says("late. The student is now on hold"));
    snprintf(form, sizeof form, "action=look&pin=%s", pin);
    check("the PIN is dead", askAs(GATE, form) == 200 && !isDone());
    check("the gate shows the movement", askAs(GATE, "action=home") == 200 && says("\"late\":true"));
    check("a lost PIN: search by matric number", askAs(GATE, "action=look&matric=eco/24/0078") == 200 && says("Ibrahim Lawal"));
    check("an unknown matric number", askAs(GATE, "action=look&matric=XYZ") == 200 && says("Nobody"));

    check("the report is a file", askAs(AFFAIRS, "action=report") == 200 && isFile() && says("\"No.\",\"Matric no.\""));
    check("the next answer is not", askAs(AFFAIRS, "action=history&matric=CSC/24/0101") == 200 && !isFile() && !says("ECO/24/0078"));
    check("a QR code for a link", ask("action=qr&link=https%3A%2F%2Fexample.com%2Fpractice%3Fcopy%3Dabc") == 200 && says("\"qr\":\"1111111"));

    check("the copy wakes up with the same clock", nextTick() > 0 && startWebsite(1) == 1 &&
          askAs(STUDENT, "action=home") == 200 && says("Returned late"));
    check("start again", ask("action=again") == 200 && askAs(STUDENT, "action=home") == 200 && !says("Returned late"));
    while (ask("action=clock&hours=24") == 200 && isDone())
    {
        /* keep going until the clock refuses */
    }
    check("the clock has a limit", says("cannot go further"));
}

/* ---- The real website ---- */

static void testRealWebsite(void)
{
    char first[80], second[80];
    char form[600];
    int  i;

    removeFiles();
    setClockAhead(0);
    check("a new website starts", startWebsite(0) == 1);
    check("it says that it is empty", ask("action=home") == 401 && says("\"empty\":true"));
    check("practice actions do not work here", ask("action=people") == 401 && ask("action=clock&hours=1") == 401);
    check("nobody can just choose a person", askAs(AFFAIRS, "action=home") == 401);
    check("set-up needs the key", ask("action=setup&id=SA01&name=Mrs+Adebayo&password=a+long+password") == 403);
    check("set-up needs a good password", ask("action=setup&keyOk=1&id=SA01&name=Mrs+Adebayo&password=short") == 200 && !isDone());
    check("the website is set up", ask("action=setup&keyOk=1&id=sa01&name=Mrs+Adebayo&password=a+long+password") == 200 && isDone());
    strcpy(first, tokenPlace());
    check("the browser gets a token", strlen(first) == 64);
    check("set-up works only once", ask("action=setup&keyOk=1&id=SA02&name=Me&password=another+password") == 403);

    snprintf(form, sizeof form, "token=%s&action=home", first);
    check("the token opens the page", ask(form) == 200 && says("\"role\":\"Student Affairs\""));
    snprintf(form, sizeof form, "token=%s&action=addstaff&id=W01&name=Mr+Hassan&role=Warden&hall=Hall+1&password=wardenpass", first);
    check("a warden is added", ask(form) == 200 && isDone());
    snprintf(form, sizeof form, "token=%s&action=addstudent&matric=csc%%2F24%%2F0001&name=%%E1%%BB%%8Cl%%C3%%A1&hall=Hall+1&guardian=Mr+A&phone=08000000001&email=&password=studentpass", first);
    check("a student is added", ask(form) == 200 && isDone());
    snprintf(form, sizeof form, "token=%s&action=students", first);
    check("letters with marks are kept", ask(form) == 200 && says("\xE1\xBB\x8Cl\xC3\xA1") && says("CSC/24/0001"));
    check("no password is ever shown", !says("password") && !says("60000:"));

    check("a wrong password", ask("action=login&from=1.2.3.4&id=W01&password=wrong") == 200 && !isDone() && tokenPlace()[0] == '\0');
    check("the right password", ask("action=login&from=1.2.3.4&id=w01&password=wardenpass") == 200 && isDone());
    strcpy(second, tokenPlace());
    snprintf(form, sizeof form, "token=%s&action=students", second);
    check("a warden cannot see the student list", ask(form) == 403);

    for (i = 0; i < 4; i++)
    {
        ask("action=login&from=1.2.3.4&id=W01&password=wrong");
    }
    check("after five wrong passwords, wait", ask("action=login&from=1.2.3.4&id=W01&password=wardenpass") == 429);
    check("another network does not have to wait", ask("action=login&from=5.6.7.8&id=W01&password=wardenpass") == 200 && isDone());
    check("still waiting after a restart", startWebsite(0) == 1 && ask("action=login&from=1.2.3.4&id=W01&password=wardenpass") == 429);

    snprintf(form, sizeof form, "token=%s&action=home", second);
    check("still logged in after a restart", ask(form) == 200);
    check("the saved session does not hold the token", strstr(findFile("sessions.txt")->text, second) == NULL);
    snprintf(form, sizeof form, "token=%s&action=password&old=wardenpass&new=newwardenpass", second);
    check("the password is changed", ask(form) == 200 && isDone() && strlen(tokenPlace()) == 64);
    snprintf(form, sizeof form, "token=%s&action=home", second);
    check("other browsers are logged out", ask(form) == 401 && says("\"empty\":false"));

    ask("action=login&from=5.6.7.8&id=W01&password=newwardenpass");
    strcpy(second, tokenPlace());
    snprintf(form, sizeof form, "token=%s&action=removestaff&id=W01", first);
    check("the warden is removed", ask(form) == 200 && isDone());
    snprintf(form, sizeof form, "token=%s&action=home", second);
    check("and is logged out", ask(form) == 401);
    snprintf(form, sizeof form, "token=%s&action=removestaff&id=SA01", first);
    check("the last Student Affairs account stays", ask(form) == 200 && !isDone());

    snprintf(form, sizeof form, "token=%s&action=logout", first);
    check("logging out", ask(form) == 200 && strcmp(tokenPlace(), "-") == 0);
    snprintf(form, sizeof form, "token=%s&action=home", first);
    check("the old token is dead", ask(form) == 401);
    check("an unknown action", ask("action=nothing") == 404);
    check("an empty request", ask("") == 404);

    hostWrite("exeats.txt", "this is damaged\n");
    check("a damaged file is noticed", startWebsite(0) == 0);
}

/* Sends nonsense, to prove that it can never crash the website. */
static void testNonsense(void)
{
    const char *names[] = { "action", "id", "pin", "matric", "type", "destination", "reason", "leave", "back",
                            "why", "name", "hall", "guardian", "phone", "email", "password", "role", "start",
                            "end", "hours", "link", "agreed", "place", "old", "new", "token", "as" };
    const char *values[] = { "home", "apply", "check", "cancel", "more", "approve", "refuse", "decidemore", "look",
                             "out", "in", "students", "staff", "messages", "history", "report", "addstudent",
                             "editstudent", "removestudent", "addstaff", "removestaff", "resetpassword",
                             "addclosed", "removeclosed", "people", "clock", "qr", "CSC/24/0101", "W02", "SA01",
                             "SEC01", "Day", "Home", "Emergency", "1", "9", "-5", "99999999999", "%", "%zz", "%00",
                             "%E1%BB", "|||", "08/01/2027+10:00", "31/12/2026+23:59", "01/01/2027+00:00", "Warden",
                             "Hall+2", "08000000101", "a@b.c", "longenough", "%22%5C%0A%01" };
    static char form[16000];
    int used, i, j, k;
    int wrong = 0;

    removeFiles();
    startWebsite(1);
    srand(7);
    for (i = 0; i < 20000; i++)
    {
        used = snprintf(form, sizeof form, "as=%s", values[27 + rand() % 4]);
        for (j = rand() % 9; j >= 0; j--)
        {
            used += snprintf(form + used, sizeof form - (size_t)used, "&%s=%s", names[rand() % 27], values[rand() % 52]);
            if (rand() % 40 == 0)
            {
                for (k = rand() % 900; k > 0; k--)
                {
                    form[used++] = (char)(33 + rand() % 220);
                }
                form[used] = '\0';
            }
        }
        /* Most of these should reach a real action. */
        used += snprintf(form + used, sizeof form - (size_t)used, "&action=%s", values[rand() % 27]);
        wrong += ask(form) == 500;
    }
    check("20,000 strange requests are answered", wrong == 0 && ask("action=people") == 200);
    check("the records can still be loaded", startWebsite(1) == 1);
}

int main(void)
{
    testPractice();
    testRealWebsite();
    testNonsense();
    removeFiles();
    printf("\n%d checks passed, %d failed.\n", passed, failed);
    return failed != 0;
}
