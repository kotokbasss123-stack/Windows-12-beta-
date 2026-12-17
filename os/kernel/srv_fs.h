#pragma once

#include <stddef.h>

int fs_client_list(char names[][13], int max);
int fs_client_read(const char *name83, char *out, size_t max);
