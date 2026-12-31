/*
 * answers.c
 * Turns every answer, type and status into words. The website and the
 * terminal version both use these sentences, so they always say the same thing.
 */
#include <stdio.h>
#include <string.h>
#include "answers.h"
#include "models.h"

/* Returns the sentence that explains an answer. */
const char *answerText(int answer)
{
    static char text[100];

    switch (answer)
    {
        case ALLOWED:           return "Done.";
        case ACADEMIC_HOLD:     return "You are on academic hold. See Student Affairs.";
        case DISCIPLINARY_HOLD: return "You are on disciplinary hold. See Student Affairs.";
        case OPEN_EXEAT:        return "You already have an exeat that is not finished.";
        case DATE_PASSED:       return "The leaving date has already passed.";
        case RETURN_FIRST:      return "The return time must be after the leaving time, and still ahead of now.";
        case NOT_SAME_DAY:      return "A day exeat must start and end on the same date.";
        case NOT_OVERNIGHT:     return "For a trip on one date, choose a day exeat.";
        case CLOSED_PERIOD:     return "Home exeats are closed on those dates.";
        case LIST_FULL:         return "The list is full. Tell Student Affairs.";
        case NOT_YOURS:         return "You cannot decide on this one, or it has already been decided.";
        case NOTHING_TO_CANCEL: return "There is nothing to cancel.";
        case NOT_OUT:           return "You can ask for more time only while you are out.";
        case NOT_LATER:         return "The new return time must be later than the old one.";
        case WHY_MISSING:       return "Give a reason, so the student knows why.";
        case NOT_USABLE:        return "No usable pass was found. It may be wrong, already used, cancelled or expired.";
        case NOT_APPROVED:      return "This exeat is not approved yet. The hostel and Student Affairs must both approve it first.";
        case NOT_TODAY:         return "This pass can only be used to leave on its leaving date.";
        case NOT_FOUND:         return "Nobody has that number.";
        case MISSING:           return "Fill in every field.";
        case BAD_ID:            return "Use only letters, numbers, / and - in an ID.";
        case TAKEN:             return "That number is already registered.";
        case BAD_PHONE:         return "A phone number has 11 digits and starts with 0.";
        case BAD_EMAIL:         return "That email address does not look right.";
        case BAD_DATES:         return "Check the dates.";
        case LAST_ONE:          return "Keep at least one Student Affairs account.";
        case NOT_FINISHED:      return "This student has an exeat that is not finished.";
        case WRONG_LOGIN:       return "Wrong ID or password.";
        case WRONG_PASSWORD:    return "Your current password is wrong.";
        case PASSWORD_LENGTH:   return "A password needs 8 to 64 characters.";
        case NOT_SAVED:         return "The change could not be saved.";
        case NO_TOWN:           return "Choose the nearest town from the list.";
        case TOO_FAR:           return "That is not enough time for the road there and back.";
        case NOT_TRAVELLING:    return "There is no trip to share.";
        case NOT_SHARED:        return "Location sharing is switched off.";
        case NOT_EXACT:         return "The phone does not know its place well enough. Switch on its location.";
        case NOT_ON_ROAD:       return "Choose a place on your road.";
        case SHORT_NOTICE:
            sprintf(text, "A home exeat needs %d hours of notice.", NOTICE_HOURS);
            return text;
        case HOME_LIMIT:
            sprintf(text, "You have reached the limit of home exeats in that month (%d).", HOME_PER_MONTH);
            return text;
        case ASKED_TOO_OFTEN:
            sprintf(text, "You have sent %d requests today. See Student Affairs.", ASK_PER_DAY);
            return text;
        default:                return "That is not allowed.";
    }
}

/* ---- Names. Position 0 is used when a name or number is not known. ---- */

static const char *typeNames[]     = { "?", "Day", "Home", "Emergency" };
static const char *statusNames[]   = { "?", "Pending", "Approved", "Refused", "Cancelled",
                                       "Expired", "Out", "Overdue", "Returned", "Returned late" };
static const char *roleNames[]     = { "?", "Student", "Warden", "Student Affairs", "Security" };
static const char *deliveryNames[] = { "?", "Saved", "Sent", "Failed" };

/* Returns the position of a name in a list of names, or 0 if it is not there. */
static int findName(const char *names[], int count, const char *name)
{
    int i;

    for (i = 1; i < count; i++)
    {
        if (strcmp(names[i], name) == 0)
        {
            return i;
        }
    }
    return 0;
}

const char *typeName(int type)         { return typeNames[type >= 1 && type <= 3 ? type : 0]; }
const char *statusName(int status)     { return statusNames[status >= 1 && status <= 9 ? status : 0]; }
const char *roleName(int role)         { return roleNames[role >= 1 && role <= 4 ? role : 0]; }
const char *deliveryName(int delivery) { return deliveryNames[delivery >= 1 && delivery <= 3 ? delivery : 0]; }

int typeFromName(const char *name)     { return findName(typeNames, 4, name); }
int statusFromName(const char *name)   { return findName(statusNames, 10, name); }
int roleFromName(const char *name)     { return findName(roleNames, 5, name); }
int deliveryFromName(const char *name) { return findName(deliveryNames, 4, name); }
