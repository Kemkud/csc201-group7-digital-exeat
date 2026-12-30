/*
 * menus.h
 * Declares the menu of each kind of user.
 */
#ifndef MENUS_H
#define MENUS_H

#include "../core/models.h"

void studentMenu(Records *r, int position);
void wardenMenu(Records *r, int position);
void affairsMenu(Records *r, int position);
void securityMenu(Records *r, int position);

void reviewRequests(Records *r, const Staff *who);
void newPassword(Records *r, int role, int position);

#endif
