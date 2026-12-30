/*
 * input.c
 * Reads and checks everything the user types: text, numbers, yes or no, dates.
 * Every screen uses these functions, so no check is written twice.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "input.h"
#include "screen.h"
#include "../core/dates.h"
#include "../core/text.h"

/* Shows a question and reads one line exactly as it was typed. */
static void readRaw(const char *question, char *out, int size)
{
    int c;

    printf("%s", question);
    fflush(stdout);

    if (fgets(out, size, stdin) == NULL)
    {
        printf("\n");
        exit(0);                    /* nothing more can be typed, so stop */
    }

    if (strchr(out, '\n') == NULL)
    {
        /* The answer was too long: throw away the rest of the line. */
        do
        {
            c = getchar();
        } while (c != '\n' && c != EOF);
    }
    out[strcspn(out, "\r\n")] = '\0';
}

/*
 * Shows a question and reads one line of text into out, without spaces at the ends.
 * size is the space in out, so a long answer can never overflow it.
 */
void readLine(const char *question, char *out, int size)
{
    char typed[300];

    readRaw(question, typed, sizeof typed);
    copyText(out, size, typed);
}

/* Same as readLine(), but keeps asking until something is typed. */
void readRequired(const char *question, char *out, int size)
{
    readLine(question, out, size);
    while (out[0] == '\0')
    {
        printf("This cannot be empty.\n");
        readLine(question, out, size);
    }
}

/* Reads a matric number or staff ID and changes it to capital letters. */
void readId(const char *question, char *out, int size)
{
    readRequired(question, out, size);
    toUpperText(out);
}

/* Reads a password without showing it. */
void readPassword(const char *question, char *out, int size)
{
    showTyping(0);
    readRaw(question, out, size);
    showTyping(1);
    printf("\n");
}

/* Reads a whole number from min to max and returns it. */
int readInt(const char *question, int min, int max)
{
    char line[32];
    char extra;
    int  number;

    while (1)
    {
        readLine(question, line, sizeof line);
        if (sscanf(line, "%d %c", &number, &extra) == 1 && number >= min && number <= max)
        {
            return number;
        }
        printf("Enter a number from %d to %d.\n", min, max);
    }
}

/* Asks a yes or no question. Returns 'Y' or 'N'. */
char askYesNo(const char *question)
{
    char line[16];
    char answer;

    while (1)
    {
        readLine(question, line, sizeof line);
        answer = (char)toupper((unsigned char)line[0]);
        if (answer == 'Y' || answer == 'N')
        {
            return answer;
        }
        printf("Type Y for yes or N for no.\n");
    }
}

/* Keeps asking until a real date and time is typed, then returns it. */
time_t readDateTime(const char *question)
{
    char   line[32];
    time_t result;

    readLine(question, line, sizeof line);
    while (!parseDateTime(line, &result))
    {
        printf("That is not a real date and time. Example: 08/01/2027 18:00\n");
        readLine(question, line, sizeof line);
    }
    return result;
}
