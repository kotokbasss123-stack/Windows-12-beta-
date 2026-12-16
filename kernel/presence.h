#ifndef W12_PRESENCE_H
#define W12_PRESENCE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PRESENCE_LEFT = 0,
    PRESENCE_NEAR = 1,
    PRESENCE_AT_DESK = 2
} presence_state_t;

typedef void (*presence_callback_t)(presence_state_t state, void *user_data);

typedef struct presence_config {
    const char *trusted_device_mac;
    int32_t near_rssi_dbm;
    int32_t at_desk_rssi_dbm;
    uint32_t leave_grace_ms;
} presence_config_t;

int presence_start(const presence_config_t *cfg, presence_callback_t cb, void *user_data);
void presence_stop(void);
presence_state_t presence_current(void);

#endif
