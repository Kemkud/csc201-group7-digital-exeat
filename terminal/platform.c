/*
 * platform.c (terminal version)
 * Saves files in the data folder of this computer, and gets random numbers from
 * its operating system. The website has its own platform.c that does the same jobs.
 */
#define _CRT_RAND_S                 /* switches on rand_s() on Windows */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/platform.h"
#include "folder.h"

static char folder[80] = "data";    /* where the files are kept */

/* Chooses the folder where the files are kept. The tests use a folder of their own. */
void setDataFolder(const char *path)
{
    snprintf(folder, sizeof folder, "%s", path);
}

/* Opens one of the data files. mode is "rb" to read or "wb" to write. */
static FILE *openData(const char *name, const char *mode)
{
    char path[120];

    snprintf(path, sizeof path, "%s/%s", folder, name);
    return fopen(path, mode);
}

/* Returns 1 if files can be saved in the data folder, or 0 if they cannot. */
int folderWorks(void)
{
    FILE *file = openData("test.tmp", "wb");
    char  path[120];

    if (file == NULL)
    {
        return 0;
    }
    fclose(file);
    snprintf(path, sizeof path, "%s/test.tmp", folder);
    remove(path);
    return 1;
}

int readFile(const char *name, char *out, int size)
{
    FILE *file = openData(name, "rb");
    char  newName[60];
    int   length;

    if (file == NULL)
    {
        /* The power may have failed while writeFile() was busy: use the new copy. */
        snprintf(newName, sizeof newName, "%s.new", name);
        file = openData(newName, "rb");
    }
    if (file == NULL)
    {
        return -1;
    }
    length = (int)fread(out, 1, (size_t)size - 1, file);
    out[length] = '\0';
    fclose(file);
    return length;
}

/*
 * The new text goes into a second file first, and then takes the old one's place.
 * If the power fails in the middle, the old file is still whole.
 */
int writeFile(const char *name, const char *text)
{
    char  path[120], newPath[130];
    FILE *file;
    int   saved;

    snprintf(path, sizeof path, "%s/%s", folder, name);
    snprintf(newPath, sizeof newPath, "%s.new", path);
    file = fopen(newPath, "wb");
    if (file == NULL)
    {
        return 0;
    }
    saved = fputs(text, file) != EOF;
    saved = fclose(file) == 0 && saved;
    if (!saved)
    {
        remove(newPath);
        return 0;
    }
    remove(path);                   /* Windows cannot rename onto a file that exists */
    return rename(newPath, path) == 0;
}

void deleteFile(const char *name)
{
    char path[120];

    snprintf(path, sizeof path, "%s/%s", folder, name);
    remove(path);
}

void randomBytes(unsigned char *out, int count)
{
#ifdef _WIN32
    unsigned int number;
    int i;

    for (i = 0; i < count; i++)
    {
        rand_s(&number);
        out[i] = (unsigned char)(number >> 8);
    }
#else
    FILE *file = fopen("/dev/urandom", "rb");

    if (file == NULL || fread(out, 1, (size_t)count, file) != (size_t)count)
    {
        printf("This computer gave no random numbers, so no safe PIN can be made.\n");
        exit(1);
    }
    fclose(file);
#endif
}
