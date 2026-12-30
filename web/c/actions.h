/*
 * actions.h
 * Declares the one function that answers every request from a web page.
 */
#ifndef ACTIONS_H
#define ACTIONS_H

#include "../../core/models.h"
#include "session.h"

int answerForm(Records *r, char token[TOKEN_SIZE]);
int answerIsFile(void);

#endif
