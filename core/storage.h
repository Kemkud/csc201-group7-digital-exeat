/*
 * storage.h
 * Declares the functions that load and save all the records.
 */
#ifndef STORAGE_H
#define STORAGE_H

#include "models.h"

int loadAll(Records *r);
int saveAll(const Records *r);

int saveStudents(const Records *r);
int saveStaff(const Records *r);
int saveExeats(const Records *r);
int saveClosed(const Records *r);
int saveNotices(const Records *r);

#endif
