#include "ipc.h"

static fs_request_t pending_req;
static int req_pending = 0;
static fs_response_t ready_resp;
static int resp_ready = 0;

void ipc_fs_submit(const fs_request_t *req, fs_response_t *resp)
{
    pending_req = *req;
    req_pending = 1;
    resp_ready = 0;

    extern void fs_server_step(void);
    fs_server_step();

    *resp = ready_resp;
}

void ipc_fs_get_request(fs_request_t *req, int *pending)
{
    *pending = req_pending;
    if (req_pending)
        *req = pending_req;
}

void ipc_fs_put_response(const fs_response_t *resp)
{
    ready_resp = *resp;
    resp_ready = 1;
    req_pending = 0;
}
