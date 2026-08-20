// AirESP32ace
// Runtime phone-GPS location used by the Hotspot/Mobile Wi-Fi profile.

#include "mobile_location.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"

#define MOBILE_LOCATION_FRESH_US (120LL * 1000000LL)
#define MOBILE_REFRESH_INTERVAL_US (60LL * 1000000LL)
#define MOBILE_REFRESH_DISTANCE_M 400.0

typedef struct {
    bool valid;
    double latitude;
    double longitude;
    float accuracy_m;
    int64_t updated_us;
    int64_t refresh_requested_us;
    double refresh_latitude;
    double refresh_longitude;
} mobile_location_state_t;

static mobile_location_state_t mobile_state;
static portMUX_TYPE mobile_lock = portMUX_INITIALIZER_UNLOCKED;

static double degrees_to_radians(double value)
{
    return value * 0.017453292519943295;
}

static double distance_m(double lat1, double lon1, double lat2, double lon2)
{
    const double p1 = degrees_to_radians(lat1);
    const double p2 = degrees_to_radians(lat2);
    const double dp = degrees_to_radians(lat2 - lat1);
    const double dl = degrees_to_radians(lon2 - lon1);
    const double a = sin(dp / 2.0) * sin(dp / 2.0) +
        cos(p1) * cos(p2) * sin(dl / 2.0) * sin(dl / 2.0);
    return 6371000.0 * 2.0 * atan2(sqrt(a), sqrt(fmax(0.0, 1.0 - a)));
}

static bool state_is_fresh(const mobile_location_state_t *state,
                           int64_t now_us)
{
    return state != NULL && state->valid && state->updated_us > 0 &&
        now_us >= state->updated_us &&
        now_us - state->updated_us <= MOBILE_LOCATION_FRESH_US;
}

bool app_mobile_location_update(double latitude,
                                double longitude,
                                float accuracy_m)
{
    if (!isfinite(latitude) || !isfinite(longitude) ||
        latitude < -90.0 || latitude > 90.0 ||
        longitude < -180.0 || longitude > 180.0) {
        return false;
    }
    if (!isfinite(accuracy_m) || accuracy_m < 0.0f) {
        accuracy_m = 0.0f;
    }

    const int64_t now_us = esp_timer_get_time();
    mobile_location_state_t previous;
    taskENTER_CRITICAL(&mobile_lock);
    previous = mobile_state;
    taskEXIT_CRITICAL(&mobile_lock);

    const bool request_refresh =
        !state_is_fresh(&previous, now_us) ||
        previous.refresh_requested_us == 0 ||
        now_us - previous.refresh_requested_us >=
            MOBILE_REFRESH_INTERVAL_US ||
        distance_m(previous.refresh_latitude,
                   previous.refresh_longitude,
                   latitude,
                   longitude) >= MOBILE_REFRESH_DISTANCE_M;

    taskENTER_CRITICAL(&mobile_lock);
    if (request_refresh) {
        mobile_state.refresh_requested_us = now_us;
        mobile_state.refresh_latitude = latitude;
        mobile_state.refresh_longitude = longitude;
    }
    mobile_state.valid = true;
    mobile_state.latitude = latitude;
    mobile_state.longitude = longitude;
    mobile_state.accuracy_m = accuracy_m;
    mobile_state.updated_us = now_us;
    taskEXIT_CRITICAL(&mobile_lock);
    return request_refresh;
}

void app_mobile_location_clear(void)
{
    taskENTER_CRITICAL(&mobile_lock);
    memset(&mobile_state, 0, sizeof(mobile_state));
    taskEXIT_CRITICAL(&mobile_lock);
}

bool app_mobile_location_apply(app_config_t *config)
{
    if (config == NULL ||
        config->active_wifi_profile != APP_WIFI_PROFILE_HOTSPOT) {
        return false;
    }

    mobile_location_state_t snapshot;
    taskENTER_CRITICAL(&mobile_lock);
    snapshot = mobile_state;
    taskEXIT_CRITICAL(&mobile_lock);
    if (!state_is_fresh(&snapshot, esp_timer_get_time())) {
        return false;
    }

    snprintf(config->location_label,
             sizeof(config->location_label),
             "Mobile GPS");
    snprintf(config->location_lat,
             sizeof(config->location_lat),
             "%.6f",
             snapshot.latitude);
    snprintf(config->location_lon,
             sizeof(config->location_lon),
             "%.6f",
             snapshot.longitude);
    return true;
}

bool app_mobile_location_is_active(void)
{
    app_config_t config;
    app_config_get(&config);
    return app_mobile_location_apply(&config);
}

void app_mobile_location_get_status(app_mobile_location_status_t *status)
{
    if (status == NULL) {
        return;
    }
    mobile_location_state_t snapshot;
    taskENTER_CRITICAL(&mobile_lock);
    snapshot = mobile_state;
    taskEXIT_CRITICAL(&mobile_lock);

    const int64_t now_us = esp_timer_get_time();
    memset(status, 0, sizeof(*status));
    status->available = state_is_fresh(&snapshot, now_us);
    status->latitude = snapshot.latitude;
    status->longitude = snapshot.longitude;
    status->accuracy_m = snapshot.accuracy_m;
    status->age_seconds = snapshot.updated_us > 0 && now_us >= snapshot.updated_us
        ? (uint32_t)((now_us - snapshot.updated_us) / 1000000LL)
        : 0;

    app_config_t config;
    app_config_get(&config);
    status->active = status->available &&
        config.active_wifi_profile == APP_WIFI_PROFILE_HOTSPOT;
}
