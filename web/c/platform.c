/*
 * platform.c (website version)
 * On a website the C code cannot open files by itself, so it asks the computer
 * that hosts the site. The four host functions are written in web/worker.js.
 * The terminal version has its own platform.c that does the same jobs.
 */
#include "../../core/platform.h"

#ifdef __wasm__
#define FROM_HOST(name) __attribute__((import_module("host"), import_name(name)))
#else
#define FROM_HOST(name)             /* the tests bring their own host functions */
#endif

FROM_HOST("read")   int  hostRead(const char *name, char *out, int size);
FROM_HOST("write")  int  hostWrite(const char *name, const char *text);
FROM_HOST("delete") void hostDelete(const char *name);
FROM_HOST("random") void hostRandom(unsigned char *out, int count);

int readFile(const char *name, char *out, int size)
{
    return hostRead(name, out, size);
}

int writeFile(const char *name, const char *text)
{
    return hostWrite(name, text);
}

void deleteFile(const char *name)
{
    hostDelete(name);
}

void randomBytes(unsigned char *out, int count)
{
    hostRandom(out, count);
}
