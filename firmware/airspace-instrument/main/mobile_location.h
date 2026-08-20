// AirESP32ace
// Runtime phone-GPS location used by the Hotspot/Mobile Wi-Fi profile.

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "app_config.h"

#define APP_MOBILE_GPS_UDP_PORT 10110

typedef struct {
    bool available;
    bool active;
    double latitude;
    double longitude;
    float accuracy_m;
    uint32_t age_seconds;
} app_mobile_location_status_t;

/* Returns true when the first fix arrived, the position moved materially, or
 * enough time passed that live data should be refreshed. */
bool app_mobile_location_update(double latitude,
                                double longitude,
                                float accuracy_m);
void app_mobile_location_clear(void);

/* Applies a fresh phone fix only while the Hotspot profile is selected. The
 * saved home coordinates are never modified. */
bool app_mobile_location_apply(app_config_t *config);
bool app_mobile_location_is_active(void);
void app_mobile_location_get_status(app_mobile_location_status_t *status);
