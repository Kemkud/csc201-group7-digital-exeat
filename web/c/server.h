/*
 * server.h
 * Declares the functions that the host of the website can call.
 */
#ifndef SERVER_H
#define SERVER_H

char  *inputPlace(void);
int    inputSize(void);
char  *outputPlace(void);
char  *tokenPlace(void);
int    isFile(void);

int    startWebsite(int practice);
int    answerRequest(void);
int    tick(void);
double nextTick(void);
int    nextNotice(void);
void   noticeDone(int id, int sent);

#endif
