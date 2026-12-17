#pragma once

#include <stddef.h>

#define FS_REQ_NONE 0
#define FS_REQ_LIST 1
#define FS_REQ_READ 2

typedef struct {
    int kind;
    char name[13];
    int max;
} fs_request_t;

typedef struct {
    int status;
    int count;
    char data[2048];
} fs_response_t;

void ipc_fs_submit(const fs_request_t *req, fs_response_t *resp);
void ipc_fs_get_request(fs_request_t *req, int *pending);
void ipc_fs_put_response(const fs_response_t *resp);
