/*
 * notify.c
 * Tells guardians about every step of a trip.
 *
 * sendNotice() puts the message in the outbox. The website then sends it by
 * email or SMS if the school has set that up. No other file knows or cares how.
 */
#include <stdio.h>
#include <string.h>
#include "notify.h"
#include "storage.h"
#include "text.h"

static char followPage[120] = "";   /* only the website has such a page */

/* Puts one message in the outbox for a student's guardian. */
void sendNotice(Records *r, const Student *s, const char *message, time_t now)
{
    Notice *n;
    int     id = 1;

    if (r->noticeCount > 0)
    {
        id = r->notices[r->noticeCount - 1].id + 1;
    }
    if (r->noticeCount == MAX_NOTICES)
    {
        /* The outbox is full, so the oldest message makes room. */
        memmove(&r->notices[0], &r->notices[1], (MAX_NOTICES - 1) * sizeof r->notices[0]);
        r->noticeCount--;
    }

    n = &r->notices[r->noticeCount];
    memset(n, 0, sizeof *n);
    n->id = id;
    n->when = now;
    copyText(n->student, sizeof n->student, s->name);
    copyText(n->phone, sizeof n->phone, s->guardianPhone);
    copyText(n->email, sizeof n->email, s->guardianEmail);
    copyText(n->text, sizeof n->text, message);
    n->delivery = DL_SAVED;
    r->noticeCount++;
    saveNotices(r);
}

/* Remembers the address of the page where a guardian can follow a trip. */
void setFollowPage(const char *address)
{
    copyText(followPage, sizeof followPage, address);
}

/* Adds the guardian's private address to a message. Without a website there is none. */
void addFollowLink(char *message, int size, const char *key)
{
    int used = (int)strlen(message);

    if (followPage[0] != '\0')
    {
        snprintf(message + used, (size_t)(size - used), " Follow the trip: %s#%s", followPage, key);
    }
}

/* Records whether a message was really sent. */
void markNotice(Records *r, int id, int delivery)
{
    int i;

    for (i = 0; i < r->noticeCount; i++)
    {
        if (r->notices[i].id == id)
        {
            r->notices[i].delivery = delivery;
            saveNotices(r);
            return;
        }
    }
}

/* Hides the middle of a phone number: 08000000101 becomes 0800****101. */
void maskPhone(const char *phone, char out[16])
{
    int length = (int)strlen(phone);

    if (length < 8 || length > 15)
    {
        strcpy(out, "****");
        return;
    }
    sprintf(out, "%.4s****%s", phone, phone + length - 3);
}
