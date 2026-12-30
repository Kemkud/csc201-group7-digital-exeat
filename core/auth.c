/*
 * auth.c
 * Keeps passwords safe and checks them.
 *
 * A real password is never saved. The program mixes it with random bytes, called
 * a salt, and puts the mix through SHA-256 thousands of times. Only the result is
 * saved, so nobody who opens the files can read a password. To check a login, the
 * program does the same work again and compares the two results.
 *
 * The method is a standard one called PBKDF2. SHA-256 comes from the lib folder.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "auth.h"
#include "answers.h"
#include "platform.h"
#include "records.h"
#include "storage.h"
#include "../lib/sha256.h"

#define HASH_ROUNDS 60000           /* more rounds make guessing slower */
#define SALT_SIZE      16
#define HASH_SIZE      32

/* Writes bytes as text, two letters for each byte. out needs count * 2 + 1 places. */
static void toHex(const BYTE *bytes, int count, char *out)
{
    int i;

    for (i = 0; i < count; i++)
    {
        sprintf(out + i * 2, "%02x", bytes[i]);
    }
}

/* Prepares SHA-256 with the password already mixed in. pad is 0x36 or 0x5c. */
static void startWithPassword(SHA256_CTX *sha, const char *password, BYTE pad)
{
    BYTE block[64];
    int  length = (int)strlen(password);
    int  i;

    for (i = 0; i < 64; i++)
    {
        block[i] = (BYTE)((i < length ? (BYTE)password[i] : 0) ^ pad);
    }
    sha256_init(sha);
    sha256_update(sha, block, 64);
}

/* Turns a password and a salt into a hash. The same input always gives the same hash. */
static void hashPassword(const char *password, const char *salt, int rounds, BYTE hash[HASH_SIZE])
{
    const BYTE first[4] = { 0, 0, 0, 1 };
    SHA256_CTX inner, outer, sha;
    BYTE       turn[HASH_SIZE];
    int        i, j;

    startWithPassword(&inner, password, 0x36);
    startWithPassword(&outer, password, 0x5c);

    for (i = 0; i < rounds; i++)
    {
        sha = inner;
        if (i == 0)
        {
            sha256_update(&sha, (const BYTE *)salt, strlen(salt));
            sha256_update(&sha, first, 4);
        }
        else
        {
            sha256_update(&sha, turn, HASH_SIZE);
        }
        sha256_final(&sha, turn);

        sha = outer;
        sha256_update(&sha, turn, HASH_SIZE);
        sha256_final(&sha, turn);

        for (j = 0; j < HASH_SIZE; j++)
        {
            hash[j] = i == 0 ? turn[j] : (BYTE)(hash[j] ^ turn[j]);
        }
    }
}

/* Changes a password into the text that is safe to save: rounds:salt:hash */
void protectPassword(const char *password, char *out, int size)
{
    BYTE random[SALT_SIZE];
    BYTE hash[HASH_SIZE];
    char salt[SALT_SIZE * 2 + 1];
    char hashText[HASH_SIZE * 2 + 1];

    randomBytes(random, SALT_SIZE);
    toHex(random, SALT_SIZE, salt);
    hashPassword(password, salt, HASH_ROUNDS, hash);
    toHex(hash, HASH_SIZE, hashText);
    snprintf(out, (size_t)size, "%d:%s:%s", HASH_ROUNDS, salt, hashText);
}

/* Returns 1 if a password is the one that was saved, or 0 if it is not. */
int passwordMatches(const char *saved, const char *password)
{
    BYTE hash[HASH_SIZE];
    char salt[SALT_SIZE * 2 + 1];
    char savedHash[HASH_SIZE * 2 + 1];
    char newHash[HASH_SIZE * 2 + 1];
    int  rounds;
    int  different = 0;
    int  i;

    if (strlen(password) > LONGEST_PASSWORD ||
        sscanf(saved, "%d:%32[0-9a-f]:%64[0-9a-f]", &rounds, salt, savedHash) != 3 ||
        strlen(savedHash) != HASH_SIZE * 2 || rounds < 1 || rounds > 1000000)
    {
        return 0;
    }
    hashPassword(password, salt, rounds, hash);
    toHex(hash, HASH_SIZE, newHash);

    /* Compare every letter, so the time taken gives no hint about the answer. */
    for (i = 0; i < HASH_SIZE * 2; i++)
    {
        different |= savedHash[i] ^ newHash[i];
    }
    return different == 0;
}

/*
 * Checks an ID and a password.
 * Returns the person's role, or ROLE_NONE if the ID or password is wrong.
 * It also puts the person's place in the student or staff list in *position.
 */
int checkLogin(const Records *r, const char *id, const char *password, int *position)
{
    int i = findStudent(r, id);

    if (i != -1)
    {
        *position = i;
        return passwordMatches(r->students[i].password, password) ? ROLE_STUDENT : ROLE_NONE;
    }

    i = findStaff(r, id);
    if (i != -1)
    {
        *position = i;
        return passwordMatches(r->staff[i].password, password) ? r->staff[i].role : ROLE_NONE;
    }

    /* Do the same work for an unknown ID, so a fast answer does not give it away. */
    if (r->staffCount > 0)
    {
        passwordMatches(r->staff[0].password, password);
    }
    return ROLE_NONE;
}

/* Lets a user choose a new password. The old one must be right. */
int changePassword(Records *r, int role, int position, const char *old, const char *fresh)
{
    const char *id = role == ROLE_STUDENT ? r->students[position].matric : r->staff[position].id;
    int         place;

    if (checkLogin(r, id, old, &place) == ROLE_NONE)
    {
        return WRONG_PASSWORD;
    }
    return setPassword(r, id, fresh);
}

/* Gives somebody a new password. Student Affairs uses this for a forgotten one. */
int setPassword(Records *r, const char *id, const char *fresh)
{
    int i;

    if (strlen(fresh) < SHORTEST_PASSWORD || strlen(fresh) > LONGEST_PASSWORD)
    {
        return PASSWORD_LENGTH;
    }

    i = findStudent(r, id);
    if (i != -1)
    {
        protectPassword(fresh, r->students[i].password, sizeof r->students[i].password);
        return saveStudents(r) ? ALLOWED : NOT_SAVED;
    }
    i = findStaff(r, id);
    if (i != -1)
    {
        protectPassword(fresh, r->staff[i].password, sizeof r->staff[i].password);
        return saveStaff(r) ? ALLOWED : NOT_SAVED;
    }
    return NOT_FOUND;
}
