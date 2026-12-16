#ifndef W12_POWER_H
#define W12_POWER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    POWER_PROFILE_GENERIC = 0,
    POWER_PROFILE_WORK,
    POWER_PROFILE_GAME,
    POWER_PROFILE_MOVIE,
    POWER_PROFILE_BATTERY_SMART
} power_profile_t;

typedef struct process_load {
    uint32_t pid;
    int32_t cpu_percent;
    int32_t gpu_percent;
    bool background;
} process_load_t;

typedef struct power_events {
    void (*on_throttled)(uint32_t pid, const char *reason, void *user);
    void (*on_reboot_ready)(void *user);
} power_events_t;

int power_init(const power_events_t *events, void *user);
void power_shutdown(void);

int power_set_profile(power_profile_t profile);

int power_throttle_process(uint32_t pid, const char *reason);
int power_kill_process(uint32_t pid);

int power_stage_update(const char *update_id);
int power_apply_update(void);
bool power_update_pending_reboot(void);
int power_defer_reboot(uint64_t minutes);

#endif
