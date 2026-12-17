// FS server: the FAT16 logic lives behind the IPC boundary. Clients never
// call fat16_* directly; they send messages through ipc_fs_submit().
#include "srv_fs.h"

#include "fat16.h"
#include "ipc.h"
#include "lib.h"

void fs_server_step(void)
{
    fs_request_t req;
    int pending;

    ipc_fs_get_request(&req, &pending);
    if (!pending)
        return;

    fs_response_t resp;
    resp.status = 0;
    resp.count = 0;
    resp.data[0] = 0;

    if (req.kind == FS_REQ_LIST) {
        resp.count = fat16_list((char (*)[13])resp.data, req.max < 16 ? req.max : 16);
        resp.status = resp.count >= 0 ? 0 : -1;
    } else if (req.kind == FS_REQ_READ) {
        int n = fat16_read(req.name, resp.data, sizeof(resp.data) - 1);
        resp.status = n < 0 ? -1 : n;
        resp.count = n;
    } else {
        resp.status = -1;
    }

    ipc_fs_put_response(&resp);
}

int fs_client_list(char names[][13], int max)
{
    fs_request_t req;
    req.kind = FS_REQ_LIST;
    req.name[0] = 0;
    req.max = max;

    fs_response_t resp;
    ipc_fs_submit(&req, &resp);

    if (resp.status != 0)
        return resp.count;
    memcpy(names, resp.data, (size_t)resp.count * 13);
    return resp.count;
}

int fs_client_read(const char *name83, char *out, size_t max)
{
    fs_request_t req;
    req.kind = FS_REQ_READ;
    req.max = 0;

    size_t i = 0;
    for (; i < sizeof(req.name) - 1 && name83[i]; i++)
        req.name[i] = name83[i];
    req.name[i] = 0;

    fs_response_t resp;
    ipc_fs_submit(&req, &resp);

    if (resp.status < 0)
        return -1;
    size_t n = resp.count < (int)max ? (size_t)resp.count : max - 1;
    memcpy(out, resp.data, n);
    out[n] = 0;
    return (int)n;
}
