#include "mem.h"

#include <stddef.h>
#include <stdint.h>

#define FRAME_SIZE 4096u
#define PMM_BASE 0x18000u
#define PMM_END 0x5F000u
#define FRAME_COUNT ((PMM_END - PMM_BASE) / FRAME_SIZE)

static uint8_t frame_used[FRAME_COUNT];
static size_t frames_in_use = 0;

void mem_init(void)
{
    for (size_t i = 0; i < FRAME_COUNT; i++)
        frame_used[i] = 0;
    frames_in_use = 0;
}

void *pmm_alloc_frame(void)
{
    for (size_t i = 0; i < FRAME_COUNT; i++) {
        if (!frame_used[i]) {
            frame_used[i] = 1;
            frames_in_use++;
            return (void *)(uintptr_t)(PMM_BASE + i * FRAME_SIZE);
        }
    }
    return (void *)0;
}

void pmm_free_frame(void *frame)
{
    uintptr_t addr = (uintptr_t)frame;
    if (addr < PMM_BASE || addr >= PMM_END || (addr - PMM_BASE) % FRAME_SIZE)
        return;
    size_t i = (addr - PMM_BASE) / FRAME_SIZE;
    if (frame_used[i]) {
        frame_used[i] = 0;
        frames_in_use--;
    }
}

typedef struct heap_block {
    size_t size;
    int free;
    struct heap_block *next;
} heap_block_t;

static heap_block_t *heap_head = NULL;
static char heap_pool[64 * 1024];

static void heap_init(void)
{
    heap_head = (heap_block_t *)heap_pool;
    heap_head->size = sizeof(heap_pool) - sizeof(heap_block_t);
    heap_head->free = 1;
    heap_head->next = NULL;
}

void *kmalloc(size_t size)
{
    if (!heap_head)
        heap_init();
    if (size == 0)
        return NULL;

    size = (size + 15) & ~(size_t)15;

    for (heap_block_t *b = heap_head; b; b = b->next) {
        if (!b->free || b->size < size)
            continue;

        if (b->size >= size + sizeof(heap_block_t) + 16) {
            heap_block_t *split = (heap_block_t *)((char *)b + sizeof(heap_block_t) + size);
            split->size = b->size - size - sizeof(heap_block_t);
            split->free = 1;
            split->next = b->next;
            b->next = split;
            b->size = size;
        }
        b->free = 0;
        return (char *)b + sizeof(heap_block_t);
    }
    return NULL;
}

void kfree(void *ptr)
{
    if (!ptr)
        return;
    heap_block_t *b = (heap_block_t *)((char *)ptr - sizeof(heap_block_t));
    if ((char *)b < heap_pool || (char *)b >= heap_pool + sizeof(heap_pool))
        return;
    b->free = 1;

    for (heap_block_t *cur = heap_head; cur && cur->next; cur = cur->next) {
        if (cur->free && cur->next->free) {
            cur->size += sizeof(heap_block_t) + cur->next->size;
            cur->next = cur->next->next;
        }
    }
}
