#include <stdio.h>
#include <string.h>

#include "fat16.h"
#include "mem.h"

static int fails = 0;

#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);     \
            fails++;                                                   \
        }                                                              \
    } while (0)

static uint8_t disk[2048 * 512];

static int mem_read(uint32_t lba, uint32_t count, void *buf)
{
    if (lba + count > 2048)
        return -1;
    memcpy(buf, disk + (size_t)lba * 512, (size_t)count * 512);
    return 0;
}

static void put16(uint8_t *b, int off, uint16_t v)
{
    b[off] = (uint8_t)v;
    b[off + 1] = (uint8_t)(v >> 8);
}

static void put32(uint8_t *b, int off, uint32_t v)
{
    for (int i = 0; i < 4; i++)
        b[off + i] = (uint8_t)(v >> (8 * i));
}

static void build_fat(void)
{
    memset(disk, 0, sizeof(disk));
    uint8_t *bp = disk;
    bp[510] = 0x55;
    bp[511] = 0xAA;
    put16(bp, 11, 512);
    bp[13] = 4;
    put16(bp, 14, 1);
    bp[16] = 2;
    put16(bp, 17, 32);
    put16(bp, 19, 2048);
    bp[21] = 0xF8;
    put16(bp, 22, 8);

    const char *text = "hello from Gomios FAT16";
    size_t len = strlen(text);

    uint16_t chain[2] = { 2, 3 };
    for (int c = 0; c < 2; c++) {
        int next = c + 1 < 2 ? chain[c + 1] : 0xFFFF;
        put16(disk + 512, chain[c] * 2, (uint16_t)next);
    }
    memcpy(disk + 512, (uint8_t[]){ 0xF8, 0xFF, 0xFF, 0xFF }, 4);

    uint32_t data_lba = 19;
    memcpy(disk + data_lba * 512, text, len);

    uint8_t *e = disk + 17 * 512;
    memcpy(e, "HELLO   TXT", 11);
    e[11] = 0x20;
    put16(e, 26, 2);
    put32(e, 28, (uint32_t)len);

    const char *big = "A";
    (void)big;
}

static void test_fat16(void)
{
    CHECK(fat16_mount(mem_read) == 0);

    char names[16][13];
    int n = fat16_list(names, 16);
    CHECK(n == 1);
    CHECK(n >= 1 && strcmp(names[0], "HELLO.TXT") == 0);

    char buf[256];
    int got = fat16_read("hello.txt", buf, sizeof(buf));
    CHECK(got == (int)strlen("hello from Gomios FAT16"));
    CHECK(strcmp(buf, "hello from Gomios FAT16") == 0);
    CHECK(fat16_read("NOPE.TXT", buf, sizeof(buf)) < 0);
}

static void test_mem(void)
{
    mem_init();

    void *a = pmm_alloc_frame();
    void *b = pmm_alloc_frame();
    CHECK(a != NULL && b != NULL && a != b);
    pmm_free_frame(a);
    CHECK(pmm_alloc_frame() == a);

    for (int i = 0; i < 5000; i++) {
        if (!pmm_alloc_frame()) {
            CHECK(1);
            break;
        }
    }
    CHECK(pmm_alloc_frame() == NULL);

    void *x = kmalloc(100);
    void *y = kmalloc(200);
    CHECK(x != NULL && y != NULL);
    memset(x, 0xAB, 100);
    kfree(x);
    void *z = kmalloc(64);
    CHECK(z != NULL);
    kfree(y);
    kfree(z);
    CHECK(kmalloc(0) == NULL);
}

int main(void)
{
    build_fat();
    test_fat16();
    test_mem();
    if (fails) {
        printf("%d check(s) failed\n", fails);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
