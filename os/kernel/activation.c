#include "activation.h"

#include "lib.h"
#include "promo_hashes.h"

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

int activation_check(const char *code)
{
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
