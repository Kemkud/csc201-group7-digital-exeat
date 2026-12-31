/*
 * records.c
 * Finds people and exeats, and changes the lists. Only Student Affairs can reach
 * the functions that change something, because only its pages call them.
 */
#include <string.h>
#include <ctype.h>
#include "records.h"
#include "answers.h"
#include "auth.h"
#include "rules.h"
#include "storage.h"
#include "trail.h"

/* ---- Finding. Each function returns a position in a list, or -1 for nobody. ---- */

int findStudent(const Records *r, const char *matric)
{
    int i;

    for (i = 0; i < r->studentCount; i++)
    {
        if (strcmp(r->students[i].matric, matric) == 0)
        {
            return i;
        }
    }
    return -1;
}

int findStaff(const Records *r, const char *id)
{
    int i;

    for (i = 0; i < r->staffCount; i++)
    {
        if (strcmp(r->staff[i].id, id) == 0)
        {
            return i;
        }
    }
    return -1;
}

int findExeat(const Records *r, int id)
{
    int i;

    for (i = 0; i < r->exeatCount; i++)
    {
        if (r->exeats[i].id == id)
        {
            return i;
        }
    }
    return -1;
}

/* Finds one of a student's own exeats. Returns NULL if it belongs to somebody else. */
Exeat *findOwnExeat(Records *r, const Student *s, int id)
{
    int i = findExeat(r, id);

    if (i == -1 || strcmp(r->exeats[i].matric, s->matric) != 0)
    {
        return NULL;
    }
    return &r->exeats[i];
}

/* Returns 1 if a hall has a warden, or 0 if it has none. */
int hallHasWarden(const Records *r, const char *hall)
{
    int i;

    for (i = 0; i < r->staffCount; i++)
    {
        if (r->staff[i].role == ROLE_WARDEN && strcmp(r->staff[i].hall, hall) == 0)
        {
            return 1;
        }
    }
    return 0;
}

/* ---- Checking what was typed ---- */

/* Returns 1 if an ID has only letters, numbers, / and -, such as CSC/24/0101. */
int validId(const char *id)
{
    int i;

    for (i = 0; id[i] != '\0'; i++)
    {
        if (!isalnum((unsigned char)id[i]) && id[i] != '/' && id[i] != '-')
        {
            return 0;
        }
    }
    return i >= 3;
}

/* Returns 1 for an 11-digit number that starts with 0, such as 08000000101. */
int validPhone(const char *phone)
{
    int i;

    for (i = 0; phone[i] != '\0'; i++)
    {
        if (!isdigit((unsigned char)phone[i]))
        {
            return 0;
        }
    }
    return i == 11 && phone[0] == '0';
}

/* Returns 1 if an email address looks right. An empty one is allowed. */
int validEmail(const char *email)
{
    const char *at = strchr(email, '@');

    if (email[0] == '\0')
    {
        return 1;
    }
    return at != NULL && at != email && strchr(at + 1, '@') == NULL &&
           strchr(at + 1, '.') != NULL && at[1] != '.' &&
           email[strlen(email) - 1] != '.' && strpbrk(email, " ,;<>\"") == NULL;
}

/* Checks the parts of a student's record that Student Affairs can type. */
static int checkStudent(const Student *s)
{
    if (s->name[0] == '\0' || s->hall[0] == '\0' ||
        s->guardianName[0] == '\0' || s->guardianPhone[0] == '\0')
    {
        return MISSING;
    }
    if (!validPhone(s->guardianPhone))
    {
        return BAD_PHONE;
    }
    if (!validEmail(s->guardianEmail))
    {
        return BAD_EMAIL;
    }
    return ALLOWED;
}

/* ---- Students ---- */

/* Registers a student. Returns ALLOWED, or the reason why not. */
int addStudent(Records *r, const Student *wanted, const char *password)
{
    int answer = checkStudent(wanted);

    if (answer != ALLOWED)
    {
        return answer;
    }
    if (!validId(wanted->matric))
    {
        return BAD_ID;
    }
    if (findStudent(r, wanted->matric) != -1 || findStaff(r, wanted->matric) != -1)
    {
        return TAKEN;
    }
    if (r->studentCount == MAX_STUDENTS)
    {
        return LIST_FULL;
    }

    r->students[r->studentCount] = *wanted;
    r->studentCount++;
    answer = setPassword(r, wanted->matric, password);
    if (answer != ALLOWED)
    {
        r->studentCount--;              /* no good password, so no new student */
    }
    return answer;
}

/* Changes a student's name, hall and guardian. The matric number stays the same. */
int editStudent(Records *r, const Student *changed)
{
    int      i = findStudent(r, changed->matric);
    int      answer = checkStudent(changed);
    Student *s;

    if (i == -1)
    {
        return NOT_FOUND;
    }
    if (answer != ALLOWED)
    {
        return answer;
    }

    s = &r->students[i];
    strcpy(s->name, changed->name);
    strcpy(s->hall, changed->hall);
    strcpy(s->guardianName, changed->guardianName);
    strcpy(s->guardianPhone, changed->guardianPhone);
    strcpy(s->guardianEmail, changed->guardianEmail);
    return saveStudents(r) ? ALLOWED : NOT_SAVED;
}

/* Removes a student who has left the school, together with the old exeats. */
int removeStudent(Records *r, const char *matric)
{
    int i = findStudent(r, matric);
    int kept = 0;
    int j;

    if (i == -1)
    {
        return NOT_FOUND;
    }
    if (hasOpenExeat(r, matric))
    {
        return NOT_FINISHED;
    }

    for (j = 0; j < r->exeatCount; j++)
    {
        if (strcmp(r->exeats[j].matric, matric) != 0)
        {
            r->exeats[kept] = r->exeats[j];
            kept++;
        }
        else
        {
            deleteTrail(r->exeats[j].id);
        }
    }
    r->exeatCount = kept;

    r->studentCount--;
    memmove(&r->students[i], &r->students[i + 1],
            (size_t)(r->studentCount - i) * sizeof r->students[0]);

    /* Exeats first: an exeat without a student would count as a damaged file. */
    return saveExeats(r) && saveStudents(r) ? ALLOWED : NOT_SAVED;
}

/* Places or clears the two holds. 1 means on hold, 0 means clear. */
int setHold(Records *r, const char *matric, int academic, int disciplinary)
{
    int i = findStudent(r, matric);

    if (i == -1)
    {
        return NOT_FOUND;
    }
    r->students[i].academicHold = academic != 0;
    r->students[i].disciplinaryHold = disciplinary != 0;
    return saveStudents(r) ? ALLOWED : NOT_SAVED;
}

/* ---- Staff ---- */

/* Registers a staff member. Returns ALLOWED, or the reason why not. */
int addStaff(Records *r, const Staff *wanted, const char *password)
{
    int answer;

    if (wanted->name[0] == '\0' || (wanted->role == ROLE_WARDEN && wanted->hall[0] == '\0') ||
        (wanted->role != ROLE_WARDEN && wanted->role != ROLE_AFFAIRS && wanted->role != ROLE_SECURITY))
    {
        return MISSING;
    }
    if (!validId(wanted->id))
    {
        return BAD_ID;
    }
    if (findStaff(r, wanted->id) != -1 || findStudent(r, wanted->id) != -1)
    {
        return TAKEN;
    }
    if (r->staffCount == MAX_STAFF)
    {
        return LIST_FULL;
    }

    r->staff[r->staffCount] = *wanted;
    r->staffCount++;
    answer = setPassword(r, wanted->id, password);
    if (answer != ALLOWED)
    {
        r->staffCount--;                /* no good password, so no new account */
    }
    return answer;
}

/* Removes a staff member. The last Student Affairs account always stays. */
int removeStaff(Records *r, const char *id)
{
    int i = findStaff(r, id);
    int affairs = 0;
    int j;

    if (i == -1)
    {
        return NOT_FOUND;
    }
    for (j = 0; j < r->staffCount; j++)
    {
        affairs += r->staff[j].role == ROLE_AFFAIRS;
    }
    if (r->staff[i].role == ROLE_AFFAIRS && affairs == 1)
    {
        return LAST_ONE;
    }

    r->staffCount--;
    memmove(&r->staff[i], &r->staff[i + 1], (size_t)(r->staffCount - i) * sizeof r->staff[0]);
    return saveStaff(r) ? ALLOWED : NOT_SAVED;
}

/* ---- Closed dates ---- */

/* Adds a period when nobody may take a home exeat, such as exam weeks. */
int addClosed(Records *r, const ClosedDate *wanted)
{
    if (wanted->name[0] == '\0')
    {
        return MISSING;
    }
    if (wanted->from == 0 || wanted->to <= wanted->from)
    {
        return BAD_DATES;
    }
    if (r->closedCount == MAX_CLOSED)
    {
        return LIST_FULL;
    }
    r->closed[r->closedCount] = *wanted;
    r->closedCount++;
    return saveClosed(r) ? ALLOWED : NOT_SAVED;
}

/* Removes a closed period by its place in the list. */
int removeClosed(Records *r, int position)
{
    if (position < 0 || position >= r->closedCount)
    {
        return NOT_FOUND;
    }
    r->closedCount--;
    memmove(&r->closed[position], &r->closed[position + 1],
            (size_t)(r->closedCount - position) * sizeof r->closed[0]);
    return saveClosed(r) ? ALLOWED : NOT_SAVED;
}
