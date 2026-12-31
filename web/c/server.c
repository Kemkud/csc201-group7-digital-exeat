/*
 * server.c
 * The door between the C code and the computer that hosts the website. The host,
 * web/worker.js, can call only the functions that are marked with FOR_HOST here.
 */
#include <string.h>
#include "server.h"
#include "actions.h"
#include "form.h"
#include "json.h"
#include "practice.h"
#include "session.h"
#include "../../core/dates.h"
#include "../../core/notify.h"
#include "../../core/pretend.h"
#include "../../core/status.h"
#include "../../core/storage.h"

#ifdef __wasm__
#define FOR_HOST(name) __attribute__((export_name(name)))
#else
#define FOR_HOST(name)
#endif

#define ONE_HOUR 3600

static Records records;             /* everything the website knows */
static char    input[16000];        /* the host writes what a page sent here */
static char    output[1500000];     /* and reads the answer from here        */
static char    token[TOKEN_SIZE];

FOR_HOST("input")     char *inputPlace(void)  { return input; }
FOR_HOST("inputSize") int   inputSize(void)   { return sizeof input; }
FOR_HOST("output")    char *outputPlace(void) { return output; }
FOR_HOST("token")     char *tokenPlace(void)  { return token; }
FOR_HOST("isFile")    int   isFile(void)      { return answerIsFile(); }

/*
 * Starts the website, or wakes it up again.
 * practice: 1 for a practice copy, 0 for the real website.
 * Returns 1 if it is ready, or 0 if a saved file is damaged.
 */
FOR_HOST("start") int startWebsite(int practice)
{
    setPractice(practice);
    if (practice)
    {
        return loadPractice(&records);
    }
    loadSessions();
    return loadAll(&records) != -1;     /* 0 means a new website without any records */
}

/* Answers the request in input. Returns the number for the browser, such as 200. */
FOR_HOST("answer") int answerRequest(void)
{
    char followPage[120];
    int  code;

    updateStatuses(&records, timeNow());
    if (isPractice())
    {
        movePretendStudents(&records, timeNow());
    }
    jsonStart(output, sizeof output);
    setForm(input);
    getField("page", followPage, sizeof followPage);    /* the host knows the address */
    setFollowPage(followPage);
    code = answerForm(&records, token);
    memset(input, 0, sizeof input);     /* it may hold a password, so do not keep it */
    if (!jsonFits())
    {
        jsonStart(output, sizeof output);
        jsonPlain("{\"ok\":false,\"message\":\"The answer was too long.\"}");
        return 500;
    }
    return code;
}

/* Lets time do its work when nobody is using the website. Returns how much changed. */
FOR_HOST("tick") int tick(void)
{
    return updateStatuses(&records, timeNow());
}

/* Returns the real time when tick() is needed again, or 0 for never. */
FOR_HOST("nextTick") double nextTick(void)
{
    time_t when = nextChange(&records);

    return when == 0 ? 0 : (double)(when - practiceAhead());
}

/*
 * Finds a message that has not been sent yet and is less than an hour old.
 * It writes the message in output and returns its number, or 0 if there is none.
 */
FOR_HOST("nextNotice") int nextNotice(void)
{
    const Notice *n;
    int i;

    for (i = 0; i < records.noticeCount; i++)
    {
        n = &records.notices[i];
        if (n->delivery == DL_SAVED && n->when > timeNow() - ONE_HOUR)
        {
            jsonStart(output, sizeof output);
            jsonOpen(NULL, '{');
            jsonNumber("id", n->id);
            jsonNumber("when", (double)n->when);
            jsonText("student", n->student);
            jsonText("phone", n->phone);
            jsonText("email", n->email);
            jsonText("text", n->text);
            jsonClose('}');
            return n->id;
        }
    }
    return 0;
}

/* The host reports back: 1 if a message was sent, or 0 if sending failed. */
FOR_HOST("noticeDone") void noticeDone(int id, int sent)
{
    markNotice(&records, id, sent ? DL_SENT : DL_FAILED);
}
