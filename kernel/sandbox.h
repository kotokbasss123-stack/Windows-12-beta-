#ifndef W12_SANDBOX_H
#define W12_SANDBOX_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    SANDBOX_ALLOW = 0,
    SANDBOX_DENY = 1,
    SANDBOX_ASK_ONCE = 2
} sandbox_verdict_t;

typedef enum {
    CAP_FILESYSTEM_READ = 1 << 0,
    CAP_FILESYSTEM_WRITE = 1 << 2,
    CAP_NETWORK = 1 << 3,
    CAP_CAMERA = 1 << 4,
    CAP_MICROPHONE = 1 << 5,
    CAP_LOCATION = 1 << 6,
    CAP_TELEMETRY = 1 << 7
} sandbox_cap_t;

typedef struct sandbox_app {
    char app_id[128];
    uint64_t caps;
} sandbox_app_t;

int sandbox_register(const sandbox_app_t *app);
sandbox_verdict_t sandbox_check(const char *app_id, uint64_t requested_cap);
int sandbox_grant_once(const char *app_id, uint64_t cap);

#endif
