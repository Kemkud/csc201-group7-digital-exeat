/*
 * text.c
 * Cleans and copies text. Everything a user types passes through copyText(),
 * so no answer can ever overflow a field or damage a saved file.
 */
#include <string.h>
#include <ctype.h>
#include "text.h"

/*
 * Copies text into a field of a certain size. On the way it
 *   removes spaces from both ends,
 *   turns line breaks into spaces and | into /, because the files use them,
 *   and cuts text that is too long, but never in the middle of a letter like o with a dot.
 */
void copyText(char *out, int size, const char *text)
{
    int length = 0;
    int cut;
    unsigned char c;

    while (*text == ' ' || *text == '\t' || *text == '\n' || *text == '\r')
    {
        text++;
    }
    while (*text != '\0' && length < size - 1)
    {
        c = (unsigned char)*text;
        if (c == '|')
        {
            c = '/';
        }
        else if (c < 32 || c == 127)
        {
            c = ' ';
        }
        out[length] = (char)c;
        length++;
        text++;
    }

    /* Letters such as o with a dot below take 2 or 3 bytes. Drop a half one at the end. */
    if (*text != '\0')
    {
        cut = length;
        while (cut > 0 && ((unsigned char)*text & 0xC0) == 0x80 && length - cut < 4)
        {
            cut--;
            text--;
        }
        length = cut;
    }
    while (length > 0 && out[length - 1] == ' ')
    {
        length--;
    }
    out[length] = '\0';
}

/* Changes a text to capital letters, so csc/24/0101 matches CSC/24/0101. */
void toUpperText(char *text)
{
    int i;

    for (i = 0; text[i] != '\0'; i++)
    {
        text[i] = (char)toupper((unsigned char)text[i]);
    }
}
