#include "sandbox.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#define MAX_APPS 512
#define NEVER (CAP_TELEMETRY)

typedef struct sandbox_ctx {
    sandbox_app_t apps[MAX_APPS];
    size_t count;
    pthread_mutex_t lock;
} sandbox_ctx_t;

static sandbox_ctx_t *g_ctx = NULL;

int sandbox_register(const sandbox_app_t *app)
{
    if (!app || !app->app_id[0] || !g_ctx)
        return -1;

    sandbox_app_t clean = *app;
    clean.caps &= ~NEVER;

    pthread_mutex_lock(&g_ctx->lock);
    for (size_t i = 0; i < g_ctx->count; i++) {
        if (strcmp(g_ctx->apps[i].app_id, clean.app_id) == 0) {
            g_ctx->apps[i] = clean;
            pthread_mutex_unlock(&g_ctx->lock);
            return 0;
        }
    }
    if (g_ctx->count == MAX_APPS) {
        pthread_mutex_unlock(&g_ctx->lock);
        return -1;
    }
    g_ctx->apps[g_ctx->count++] = clean;
    pthread_mutex_unlock(&g_ctx->lock);
    return 0;
}

sandbox_verdict_t sandbox_check(const char *app_id, uint64_t requested_cap)
{
    if (!app_id || !g_ctx)
        return SANDBOX_DENY;
    if (requested_cap & NEVER)
        return SANDBOX_DENY;

    pthread_mutex_lock(&g_ctx->lock);
    for (size_t i = 0; i < g_ctx->count; i++) {
        if (strcmp(g_ctx->apps[i].app_id, app_id) == 0) {
            uint64_t caps = g_ctx->apps[i].caps;
            pthread_mutex_unlock(&g_ctx->lock);
            return (caps & requested_cap) ? SANDBOX_ALLOW : SANDBOX_ASK_ONCE;
        }
    }
    pthread_mutex_unlock(&g_ctx->lock);
    return SANDBOX_ASK_ONCE;
}

int sandbox_grant_once(const char *app_id, uint64_t cap)
{
    if (!app_id || !g_ctx || (cap & NEVER))
        return -1;

    pthread_mutex_lock(&g_ctx->lock);
    for (size_t i = 0; i < g_ctx->count; i++) {
        if (strcmp(g_ctx->apps[i].app_id, app_id) == 0) {
            g_ctx->apps[i].caps |= cap;
            pthread_mutex_unlock(&g_ctx->lock);
            return 0;
        }
    }
    pthread_mutex_unlock(&g_ctx->lock);
    return -1;
}

__attribute__((constructor)) static void sandbox_bootstrap(void)
{
    g_ctx = calloc(1, sizeof(*g_ctx));
    if (g_ctx)
        pthread_mutex_init(&g_ctx->lock, NULL);
}
