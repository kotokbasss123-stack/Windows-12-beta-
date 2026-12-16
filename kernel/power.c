#define _POSIX_C_SOURCE 200809L
#include "power.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TRACKED 256

typedef struct tracked_update {
    char *update_id;
    bool staged;
} tracked_update_t;

typedef struct power_ctx {
    power_events_t events;
    void *user;
    atomic_int profile;
    tracked_update_t updates[MAX_TRACKED];
    size_t update_count;
    bool reboot_pending;
    pthread_mutex_t lock;
} power_ctx_t;

static power_ctx_t *g_ctx = NULL;

static tracked_update_t *find_update(power_ctx_t *ctx, const char *update_id)
{
    for (size_t i = 0; i < ctx->update_count; i++) {
        if (strcmp(ctx->updates[i].update_id, update_id) == 0)
            return &ctx->updates[i];
    }
    return NULL;
}

int power_init(const power_events_t *events, void *user)
{
    if (!events || g_ctx)
        return -1;

    g_ctx = calloc(1, sizeof(*g_ctx));
    if (!g_ctx)
        return -1;

    g_ctx->events = *events;
    g_ctx->user = user;
    atomic_init(&g_ctx->profile, POWER_PROFILE_GENERIC);
    pthread_mutex_init(&g_ctx->lock, NULL);
    return 0;
}

void power_shutdown(void)
{
    power_ctx_t *ctx = g_ctx;
    if (!ctx)
        return;
    g_ctx = NULL;
    for (size_t i = 0; i < ctx->update_count; i++)
        free(ctx->updates[i].update_id);
    pthread_mutex_destroy(&ctx->lock);
    free(ctx);
}

int power_set_profile(power_profile_t profile)
{
    if (!g_ctx)
        return -1;
    atomic_store(&g_ctx->profile, (int)profile);

    if (profile == POWER_PROFILE_GAME) {
        power_events_t ev = g_ctx->events;
        for (uint32_t pid = 100; pid < 110; pid++)
            ev.on_throttled(pid, "game profile: background paused", g_ctx->user);
    }
    return 0;
}

int power_throttle_process(uint32_t pid, const char *reason)
{
    if (!g_ctx || !reason)
        return -1;
    if (g_ctx->events.on_throttled)
        g_ctx->events.on_throttled(pid, reason, g_ctx->user);
    return 0;
}

int power_kill_process(uint32_t pid)
{
    (void)pid;
    return g_ctx ? 0 : -1;
}

int power_stage_update(const char *update_id)
{
    if (!g_ctx || !update_id)
        return -1;

    pthread_mutex_lock(&g_ctx->lock);
    tracked_update_t *u = find_update(g_ctx, update_id);
    if (!u && g_ctx->update_count < MAX_TRACKED) {
        u = &g_ctx->updates[g_ctx->update_count++];
        u->update_id = strdup(update_id);
    }
    if (u)
        u->staged = true;
    pthread_mutex_unlock(&g_ctx->lock);
    return u ? 0 : -1;
}

int power_apply_update(void)
{
    if (!g_ctx)
        return -1;
    pthread_mutex_lock(&g_ctx->lock);
    g_ctx->reboot_pending = true;
    pthread_mutex_unlock(&g_ctx->lock);
    if (g_ctx->events.on_reboot_ready)
        g_ctx->events.on_reboot_ready(g_ctx->user);
    return 0;
}

bool power_update_pending_reboot(void)
{
    return g_ctx ? g_ctx->reboot_pending : false;
}

int power_defer_reboot(uint64_t minutes)
{
    (void)minutes;
    if (!g_ctx)
        return -1;
    g_ctx->reboot_pending = false;
    return 0;
}
