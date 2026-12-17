#include "activation.h"

#include "lib.h"
#include "promo_hashes.h"
#include "promo_keys.h"

static unsigned long long fnv1a64(const char *s)
{
    unsigned long long h = 0xCBF29CE484222325ULL;
    while (*s) {
        char c = *s++;
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');
        if (c == ' ' || c == '\n' || c == '\r')
            continue;
        h ^= (unsigned char)c;
        h *= 0x100000001B3ULL;
    }
    return h;
}

/* MAC tag scheme: code = GOMIOS-PPPPP-PTTT, body (10 chars) =
 * 7-char payload + 3-char tag. The tag encodes
 * (fnv1a64(PROMO_SECRET + payload) & 0xFFFFFFFF) % 29791 (31^3)
 * in the code
 * alphabet (base 31). Validation recomputes the tag — the kernel
 * stores only the secret, so any number of codes can be issued. */
static const char promo_alphabet[] = "23456789ABCDEFGHJKMNPQRSTUVWXYZ";

static int promo_char_value(char c)
{
    for (int i = 0; i < 32; i++)
        if (promo_alphabet[i] == c)
            return i;
    return -1;
}

static int tag_check(const char *code)
{
    char body[17];
    int n = 0;
    const char *p = code;
    while (*p && n < 16) {
        char c = *p++;
        if (c == ' ' || c == '\n' || c == '\r')
            continue;
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');
        if (c == '-')
            continue;
        body[n++] = c;
    }
    body[n] = 0;
    if (n != 16)
        return 0;
    if (body[0] != 'G' || body[1] != 'O' || body[2] != 'M' ||
        body[3] != 'I' || body[4] != 'O' || body[5] != 'S')
        return 0;

    char keyed[64];
    const char *s = PROMO_SECRET;
    int k = 0;
    while (*s && k < 63)
        keyed[k++] = *s++;
    for (int i = 6; i < 13 && k < 63; i++)
        keyed[k++] = body[i];
    keyed[k] = 0;

    unsigned int low32 = (unsigned int)fnv1a64(keyed);
    unsigned int mac = low32 % 29791u;
    int t0 = promo_char_value(body[13]);
    int t1 = promo_char_value(body[14]);
    int t2 = promo_char_value(body[15]);
    if (t0 < 0 || t1 < 0 || t2 < 0)
        return 0;
    unsigned long long given = (unsigned long long)t0
        + (unsigned long long)t1 * 31ULL
        + (unsigned long long)t2 * 961ULL;
    return (unsigned int)given == mac;
}

int activation_check(const char *code)
{
    if (tag_check(code))
        return 1;
    unsigned long long h = fnv1a64(code);
    for (int i = 0; i < PROMO_CODE_COUNT; i++)
        if (promo_hashes[i] == h)
            return 1;
    return 0;
}

static int used = 0;

int activation_is_done(void)
{
    return used;
}

void activation_mark_used(void)
{
    used = 1;
}
