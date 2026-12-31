/*
 * screen.h
 * Declares the functions that draw titles, menus, results and QR codes.
 */
#ifndef SCREEN_H
#define SCREEN_H

#include "../core/models.h"

enum Colour { C_PLAIN, C_BOLD, C_GREEN, C_RED, C_YELLOW, C_GREY };

void prepareScreen(void);
void showTyping(int on);
void printTitle(const char *title);
void printColour(int colour, const char *text);
void printStatus(int status);
void printLine(const char *label, const char *value);
void printExeat(const Records *r, const Exeat *e);
int  showMenu(const char *title, const char *options[], int count, const char *zeroOption);
void printWrapped(const char *text);
void printColumn(const char *text, int width);
void printQr(const char *text);
void showResult(const Records *r, int answer, const char *done, int noticesBefore);
void waitForEnter(void);

#endif
