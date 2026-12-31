/*
 * screen.c
 * Draws everything that looks the same on every screen:
 * the title, the menus, coloured results and the QR code.
 */
#include <stdio.h>
#include <string.h>
#include "screen.h"
#include "input.h"
#include "../core/answers.h"
#include "../core/approval.h"
#include "../core/dates.h"
#include "../core/records.h"
#include "../core/rules.h"
#include "../lib/qrcodegen.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

#define TEXT_WIDTH 74

static int colourOn = 0;            /* 1 when the terminal can show colours */

/* Finds out if this terminal can show colours. Call it once at the start. */
void prepareScreen(void)
{
#ifdef _WIN32
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD  mode;

    SetConsoleOutputCP(CP_UTF8);    /* shows letters such as o with a dot below */
    if (GetConsoleMode(console, &mode))
    {
        /* 0x0004 switches on colour codes in the Windows console. */
        colourOn = SetConsoleMode(console, mode | 0x0004) != 0;
    }
#else
    colourOn = isatty(1);
#endif
}

/*
 * Shows or hides what is typed. It is switched off while a password is typed.
 * on: 1 shows the letters again, 0 hides them.
 */
void showTyping(int on)
{
#ifdef _WIN32
    HANDLE keyboard = GetStdHandle(STD_INPUT_HANDLE);
    DWORD  mode;

    if (GetConsoleMode(keyboard, &mode))
    {
        SetConsoleMode(keyboard, on ? (mode | ENABLE_ECHO_INPUT) : (mode & ~ENABLE_ECHO_INPUT));
    }
#else
    struct termios keyboard;

    if (tcgetattr(0, &keyboard) == 0)
    {
        if (on)
        {
            keyboard.c_lflag |= ECHO;
        }
        else
        {
            keyboard.c_lflag &= ~(tcflag_t)ECHO;
        }
        tcsetattr(0, TCSANOW, &keyboard);
    }
#endif
}

/* Prints a text in a colour, or plainly if colours are not available. */
void printColour(int colour, const char *text)
{
    const char *codes[] = { "0", "1", "1;32", "1;31", "1;33", "90" };

    if (colourOn && colour != C_PLAIN)
    {
        printf("\033[%sm%s\033[0m", codes[colour], text);
    }
    else
    {
        printf("%s", text);
    }
}

/* Clears the screen and prints the heading that starts every screen. */
void printTitle(const char *title)
{
    printf(colourOn ? "\033[2J\033[H" : "\n");
    printColour(C_BOLD, "DIGITAL EXEAT SYSTEM");
    printf("%58s\n%s\n", PROJECT_GROUP, title);
    printf("------------------------------------------------------------------------------\n\n");
}

/* Prints a status in its own colour: green, yellow, red or grey. */
void printStatus(int status)
{
    int colour = C_GREY;

    switch (status)
    {
        case ST_APPROVED:
        case ST_RETURNED:
            colour = C_GREEN;
            break;

        case ST_PENDING:
        case ST_OUT:
            colour = C_YELLOW;
            break;

        case ST_REFUSED:
        case ST_OVERDUE:
        case ST_RETURNED_LATE:
            colour = C_RED;
            break;
    }
    printColour(colour, statusName(status));
}

/* Prints one line of a form: what it is, and what is written there. */
void printLine(const char *label, const char *value)
{
    printf("  %-17s%s\n", label, value);
}

/* Prints who has agreed so far: the hostel, Student Affairs and the main gate. */
static void printSteps(const Records *r, const Exeat *e)
{
    static const char *words[] = { "-", "Waiting", "", "Skipped" };
    Step steps[PLACES];
    char text[100];
    char when[20];
    int  who;
    int  i;

    readSteps(r, e, steps);
    for (i = 0; i < PLACES; i++)
    {
        if (steps[i].state != SP_DONE)
        {
            printLine(placeName(i), words[steps[i].state]);
            continue;
        }
        who = findStaff(r, steps[i].by);
        formatDateTime(steps[i].when, when, sizeof when);
        snprintf(text, sizeof text, "%s, %s", who == -1 ? steps[i].by : r->staff[who].name, when);
        printLine(placeName(i), text);
    }
}

/* Prints the details of one exeat. The pass, the approval and the gate all use it. */
void printExeat(const Records *r, const Exeat *e)
{
    const Student *s = &r->students[findStudent(r, e->matric)];
    char text[100];

    printLine("Student", s->name);
    printLine("Matric no.", s->matric);
    printLine("Hall", s->hall);
    snprintf(text, sizeof text, "No. %06d, %s, to %s", e->id, typeName(e->type), e->destination);
    printLine("Exeat", text);
    formatDateTime(e->leaveAt, text, sizeof text);
    printLine("Leaves", text);
    formatDateTime(e->returnBy, text, sizeof text);
    printLine("Back by", text);
    printf("  %-17s", "Status");
    printStatus(e->status);
    printf("\n");
    if (e->status == ST_PENDING || isUsable(e))
    {
        printSteps(r, e);
    }
}

/*
 * Shows a numbered menu and returns the number that was chosen.
 * Option 0 is always the way out, for example "Log out".
 */
int showMenu(const char *title, const char *options[], int count, const char *zeroOption)
{
    int i;

    printTitle(title);
    for (i = 0; i < count; i++)
    {
        printf("  %2d. %s\n", i + 1, options[i]);
    }
    printf("   0. %s\n\n", zeroOption);

    return readInt("Choose a number: ", 0, count);
}

/* Prints a long text in short lines, without cutting a word in half. */
void printWrapped(const char *text)
{
    int column = 0;
    int length;

    while (*text != '\0')
    {
        length = (int)strcspn(text, " ");           /* length of the next word */
        if (column > 0 && column + 1 + length > TEXT_WIDTH)
        {
            printf("\n");
            column = 0;
        }
        printf(column == 0 ? "  " : " ");
        printf("%.*s", length, text);
        column += length + 1;
        text += length;
        text += strspn(text, " ");
    }
    printf("\n");
}

/*
 * Prints a text in a column of a table: cut if it is too long, filled with spaces if
 * it is short. Letters such as o with a dot below take 2 or 3 bytes but only one
 * place on the screen, so this counts letters and not bytes.
 */
void printColumn(const char *text, int width)
{
    int letters = 0;

    while (*text != '\0')
    {
        if (((unsigned char)*text & 0xC0) != 0x80)      /* the first byte of a letter */
        {
            if (letters == width - 1)
            {
                break;                                  /* keep one space between columns */
            }
            letters++;
        }
        putchar(*text);
        text++;
    }
    printf("%*s", width - letters, "");
}

/*
 * Draws a text as a QR code in the terminal.
 * The hard work is done by qrcodegen, a free library in the lib folder.
 */
void printQr(const char *text)
{
    uint8_t qr[qrcodegen_BUFFER_LEN_FOR_VERSION(5)];
    uint8_t temp[qrcodegen_BUFFER_LEN_FOR_VERSION(5)];
    int     border = 2;
    int     size;
    int     x, y;
    int     dark;

    if (!qrcodegen_encodeText(text, temp, qr, qrcodegen_Ecc_MEDIUM, 1, 5,
                              qrcodegen_Mask_AUTO, true))
    {
        return;
    }
    size = qrcodegen_getSize(qr);

    for (y = -border; y < size + border; y++)
    {
        printf("    ");
        for (x = -border; x < size + border; x++)
        {
            dark = qrcodegen_getModule(qr, x, y);
            if (colourOn)
            {
                printf(dark ? "\033[40m  " : "\033[107m  ");
            }
            else
            {
                printf(dark ? "##" : "  ");
            }
        }
        printf(colourOn ? "\033[0m\n" : "\n");
    }
}

/*
 * Tells the user how something ended, then waits.
 * done: the words to print if it worked.
 * noticesBefore: how many messages there were before it, so new ones can be shown.
 */
void showResult(const Records *r, int answer, const char *done, int noticesBefore)
{
    const Notice *n;
    int i;

    printf("\n");
    if (answer != ALLOWED)
    {
        printColour(C_RED, "NOT DONE");
        printf("\n%s\n", answerText(answer));
    }
    else
    {
        printColour(C_GREEN, done);
        printf("\n");
        for (i = noticesBefore; i < r->noticeCount; i++)
        {
            n = &r->notices[i];
            printf("\nMessage to the guardian, %s:\n", n->phone);
            printWrapped(n->text);
        }
    }
    waitForEnter();
}

/* Holds the screen until the user has read it. */
void waitForEnter(void)
{
    char line[8];

    readLine("\nPress Enter to continue...", line, sizeof line);
}
