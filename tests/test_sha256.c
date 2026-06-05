/* Unit test for the SHA-256 implementation against FIPS 180-4 vectors. */
#include <stdio.h>
#include <string.h>
#include "../sha256.c"

static int fails = 0;
static void vec(const char *in, const char *want){
    char out[65];
    sha256_hex(in, strlen(in), out);
    int ok = strcmp(out, want) == 0;
    printf("  %s: sha256(\"%s\")\n", ok ? "PASS" : "FAIL", in);
    if(!ok){ printf("      got  %s\n      want %s\n", out, want); fails++; }
}

int main(void){
    printf("== sha256 tests ==\n");
    vec("", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    vec("abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    vec("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
        "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    printf("== %s ==\n", fails == 0 ? "ALL SHA256 TESTS PASSED" : "SOME SHA256 TESTS FAILED");
    return fails == 0 ? 0 : 1;
}
