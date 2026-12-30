/*
 * auth.h
 * Declares the functions that protect and check passwords.
 */
#ifndef AUTH_H
#define AUTH_H

#include "models.h"

#define SHORTEST_PASSWORD  8
#define LONGEST_PASSWORD  64

void protectPassword(const char *password, char *out, int size);
int  passwordMatches(const char *saved, const char *password);
int  checkLogin(const Records *r, const char *id, const char *password, int *position);
int  changePassword(Records *r, int role, int position, const char *old, const char *fresh);
int  setPassword(Records *r, const char *id, const char *fresh);

#endif
