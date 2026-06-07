#ifndef CC_AUTH_H
#define CC_AUTH_H
/* User credential store, backed by a flat file ("name<TAB>salt$sha256").
 * Passwords are stored as salted SHA-256; legacy cleartext rows still verify. */

/* 1 if an account with this name exists, 0 otherwise. */
int account_exists(const char *name);

/* 1 = credentials valid, 0 = wrong password, -1 = no such account. */
int check_login(const char *name, const char *pass);

/* Create an account. 0 = created, -1 = name already taken, -2 = I/O error. */
int register_account(const char *name, const char *pass);

#endif
