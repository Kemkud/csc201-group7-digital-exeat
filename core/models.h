/*
 * models.h
 * The structures, status names and limits that every other file shares.
 */
#ifndef MODELS_H
#define MODELS_H

#include <time.h>

#define PROJECT_GROUP   "CSC 201, Group 7"

/* How many records the program can hold */
#define MAX_STUDENTS    500
#define MAX_STAFF        60
#define MAX_EXEATS     2500
#define MAX_CLOSED       20
#define MAX_NOTICES     200

/* School rules: change a number here and the whole program follows it */
#define NOTICE_HOURS     48   /* a home exeat needs this many hours of notice */
#define HOME_PER_MONTH    1   /* home exeats allowed in one month             */
#define ASK_PER_DAY      10   /* each request sends a message to the guardian */

/* Rules about where students are */
#define BUS_SPEED        50   /* km in one hour, for a bus on these roads      */
#define ARRIVED_KM       10   /* the middle of a town can be this far away on arrival */
#define OFF_ROAD_KM      10   /* further than this from the road is worth a look */
#define WORST_METRES   2000   /* a phone that is less exact than this is not believed */
#define LINK_HOURS       24   /* how long the guardian's page stays after the return  */
#define KEEP_DAYS         7   /* how long the places are kept after the return        */

enum Role     { ROLE_NONE, ROLE_STUDENT, ROLE_WARDEN, ROLE_AFFAIRS, ROLE_SECURITY };
enum Type     { DAY = 1, HOME, EMERGENCY };
enum Status   { ST_PENDING = 1, ST_APPROVED, ST_REFUSED, ST_CANCELLED, ST_EXPIRED,
                ST_OUT, ST_OVERDUE, ST_RETURNED, ST_RETURNED_LATE };
enum Delivery { DL_SAVED = 1, DL_SENT, DL_FAILED };
enum Sharing  { SH_OFF, SH_PHONE, SH_PRETEND };     /* SH_PRETEND is for practice copies */

typedef struct {
    char matric[16];
    char name[48];
    char hall[24];
    char password[112];       /* never the real password, see auth.c */
    char guardianName[48];
    char guardianPhone[16];
    char guardianEmail[64];
    int  academicHold;        /* 1 = on hold, 0 = clear */
    int  disciplinaryHold;    /* 1 = on hold, 0 = clear */
} Student;

typedef struct {
    char id[16];
    char name[48];
    char password[112];       /* never the real password, see auth.c */
    int  role;                /* ROLE_WARDEN, ROLE_AFFAIRS or ROLE_SECURITY */
    char hall[24];            /* used for wardens only */
} Staff;

typedef struct {
    int    id;
    char   matric[16];        /* which student                      */
    int    type;              /* DAY, HOME or EMERGENCY             */
    char   destination[60];
    char   reason[120];
    time_t sentAt;            /* when the student applied           */
    time_t leaveAt;           /* planned leaving time               */
    time_t returnBy;          /* latest return time                 */
    int    status;            /* ST_PENDING, ST_APPROVED, ...       */
    char   pin[7];            /* 6 digits and the ending '\0'       */
    char   hostelBy[16];      /* the warden who approved it first   */
    time_t hostelAt;          /* when that was, or 0                */
    char   decidedBy[16];     /* who gave the last answer           */
    time_t decidedAt;         /* when that was, or 0                */
    char   note[120];         /* why it was refused                 */
    time_t exitTime;          /* 0 until security records it        */
    time_t returnTime;        /* 0 until security records it        */
    char   letOutBy[16];      /* security officer at the exit       */
    char   letInBy[16];       /* security officer at the return     */
    time_t moreTime;          /* a later return time asked for, or 0 */
    char   moreWhy[120];      /* why the student needs more time    */
    char   town[24];          /* the nearest town in towns.c        */
    int    sharing;           /* SH_OFF, or who sends the places    */
    time_t arrivedAt;         /* when the student reached the town, or 0 */
    char   key[24];           /* opens the guardian's page, or ""   */
} Exeat;

typedef struct {
    char   name[40];          /* for example "Exam weeks" */
    time_t from;
    time_t to;
} ClosedDate;

typedef struct {
    int    id;
    time_t when;
    char   student[48];
    char   phone[16];
    char   email[64];
    char   text[320];
    int    delivery;          /* DL_SAVED, DL_SENT or DL_FAILED */
} Notice;

/* Everything the program knows, kept together so it travels as one parameter */
typedef struct {
    Student    students[MAX_STUDENTS];
    int        studentCount;
    Staff      staff[MAX_STAFF];
    int        staffCount;
    Exeat      exeats[MAX_EXEATS];
    int        exeatCount;
    ClosedDate closed[MAX_CLOSED];
    int        closedCount;
    Notice     notices[MAX_NOTICES];
    int        noticeCount;
} Records;

#endif
