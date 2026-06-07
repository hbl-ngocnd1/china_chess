/* User credential store backed by DATA_FILE. Each line is
 * "name\t<salt>$<sha256(salt||password)>"; legacy cleartext lines (no '$')
 * are still accepted so pre-existing accounts keep working. */
#include "auth.h"
#include "sha256.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>

#define DATA_FILE   "data.txt"
#define AUTH_LINE_MAX    256
#define SALT_LEN    16   /* hex chars */
#define HASH_HEX    64   /* sha256 hex chars */

/* Fill out[SALT_LEN+1] with a random hex salt (NUL-terminated). */
static void gen_salt(char *out)
{
    unsigned char raw[SALT_LEN / 2];
    int got = 0, fd = open("/dev/urandom", O_RDONLY);
    if (fd >= 0) { got = (read(fd, raw, sizeof(raw)) == (ssize_t)sizeof(raw)); close(fd); }
    if (!got) { /* fallback: still varies per process/time */
        unsigned long seed = (unsigned long)time(NULL) ^ ((unsigned long)getpid() << 16);
        for (size_t i = 0; i < sizeof(raw); i++) { raw[i] = (unsigned char)(seed & 0xff); seed = seed * 1103515245UL + 12345UL; }
    }
    static const char hx[] = "0123456789abcdef";
    for (size_t i = 0; i < sizeof(raw); i++) { out[i*2] = hx[raw[i] >> 4]; out[i*2+1] = hx[raw[i] & 0xf]; }
    out[SALT_LEN] = '\0';
}

/* out[65] = hex SHA-256 of salt||password. */
static void hash_password(const char *salt, const char *pass, char *out)
{
    char buf[128];
    int n = snprintf(buf, sizeof(buf), "%s%s", salt, pass);
    if (n < 0) n = 0; else if (n > (int)sizeof(buf)) n = (int)sizeof(buf);
    sha256_hex(buf, (size_t)n, out);
}

int account_exists(const char *name)
{
    FILE *f = fopen(DATA_FILE, "r");
    if (f == NULL) return 0;
    char buf[AUTH_LINE_MAX];
    while (fgets(buf, sizeof(buf), f) != NULL) {
        buf[strcspn(buf, "\r\n")] = '\0';
        char *tok = strtok(buf, "\t");
        if (tok != NULL && strcmp(name, tok) == 0) { fclose(f); return 1; }
    }
    fclose(f);
    return 0;
}

int check_login(const char *name, const char *pass)
{
    FILE *f = fopen(DATA_FILE, "r");
    if (f == NULL) return -1;
    char buf[AUTH_LINE_MAX];
    while (fgets(buf, sizeof(buf), f) != NULL) {
        buf[strcspn(buf, "\r\n")] = '\0';
        char *tok = strtok(buf, "\t");
        if (tok == NULL || strcmp(name, tok) != 0) continue;

        char *stored = strtok(NULL, "\n");   /* "salt$hash" or legacy cleartext */
        fclose(f);
        if (stored == NULL) return 0;

        char *sep = strchr(stored, '$');
        if (sep != NULL) {
            char salt[SALT_LEN + 1], calc[HASH_HEX + 1];
            *sep = '\0';
            snprintf(salt, sizeof(salt), "%s", stored);
            hash_password(salt, pass, calc);
            return (strcmp(calc, sep + 1) == 0) ? 1 : 0;
        }
        return (strcmp(stored, pass) == 0) ? 1 : 0;   /* legacy cleartext */
    }
    fclose(f);
    return -1;
}

int register_account(const char *name, const char *pass)
{
    if (account_exists(name)) return -1;
    FILE *f = fopen(DATA_FILE, "a");
    if (f == NULL) return -2;
    char salt[SALT_LEN + 1], hash[HASH_HEX + 1];
    gen_salt(salt);
    hash_password(salt, pass, hash);
    fprintf(f, "%s\t%s$%s\n", name, salt, hash);
    fclose(f);
    return 0;
}
