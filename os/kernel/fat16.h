#pragma once

#include <stddef.h>
#include <stdint.h>

typedef int (*blk_read_fn)(uint32_t lba, uint32_t count, void *buf);

int fat16_mount(blk_read_fn read);
int fat16_list(char names[][13], int max);
int fat16_read(const char *name83, char *out, size_t max);
