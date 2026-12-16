#pragma once

#include <stddef.h>
#include <stdint.h>

void mem_init(void);
void *pmm_alloc_frame(void);
void pmm_free_frame(void *frame);

void *kmalloc(size_t size);
void kfree(void *ptr);
