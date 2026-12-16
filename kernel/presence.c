#define _POSIX_C_SOURCE 200809L
#include "presence.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct presence_ctx {
    presence_config_t cfg;
    presence_callback_t cb;
    void *user_data;
    atomic_bool running;
    atomic_int state;
    pthread_t worker;
} presence_ctx_t;

static presence_ctx_t *g_ctx = NULL;

static int32_t ble_rssi_of(const char *mac)
{
    (void)mac;
    return -55;
}

static presence_state_t classify(int32_t rssi, const presence_config_t *cfg)
{
    if (rssi >= cfg->at_desk_rssi_dbm)
        return PRESENCE_AT_DESK;
    if (rssi >= cfg->near_rssi_dbm)
        return PRESENCE_NEAR;
    return PRESENCE_LEFT;
}

static uint64_t now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

static void *presence_worker(void *arg)
{
    presence_ctx_t *ctx = arg;
    uint64_t seen_left_at = 0;
    presence_state_t reported = PRESENCE_LEFT;

    while (atomic_load(&ctx->running)) {
        presence_state_t state = classify(ble_rssi_of(ctx->cfg.trusted_device_mac), &ctx->cfg);

        if (state == PRESENCE_LEFT) {
            if (seen_left_at == 0)
                seen_left_at = now_ms();
            if (now_ms() - seen_left_at < ctx->cfg.leave_grace_ms)
                state = reported;
        } else {
            seen_left_at = 0;
        }

        if (state != reported) {
            reported = state;
            atomic_store(&ctx->state, (int)state);
            if (ctx->cb)
                ctx->cb(state, ctx->user_data);
        }

        struct timespec pause = { .tv_sec = 0, .tv_nsec = 250000000L };
        nanosleep(&pause, NULL);
    }
    return NULL;
}

int presence_start(const presence_config_t *cfg, presence_callback_t cb, void *user_data)
{
    if (!cfg || !cfg->trusted_device_mac || g_ctx)
        return -1;

    presence_ctx_t *ctx = calloc(1, sizeof(*ctx));
    if (!ctx)
        return -1;

    ctx->cfg = *cfg;
    ctx->cfg.trusted_device_mac = strdup(cfg->trusted_device_mac);
    ctx->cb = cb;
    ctx->user_data = user_data;
    atomic_init(&ctx->running, true);
    atomic_init(&ctx->state, (int)PRESENCE_LEFT);

    if (pthread_create(&ctx->worker, NULL, presence_worker, ctx) != 0) {
        free((void *)ctx->cfg.trusted_device_mac);
        free(ctx);
        return -1;
    }

    g_ctx = ctx;
    return 0;
}

void presence_stop(void)
{
    presence_ctx_t *ctx = g_ctx;
    if (!ctx)
        return;
    g_ctx = NULL;
    atomic_store(&ctx->running, false);
    pthread_join(ctx->worker, NULL);
    free((void *)ctx->cfg.trusted_device_mac);
    free(ctx);
}

presence_state_t presence_current(void)
{
    return g_ctx ? (presence_state_t)atomic_load(&g_ctx->state) : PRESENCE_LEFT;
}
