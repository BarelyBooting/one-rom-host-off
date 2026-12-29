// Copyright (c) 2026 Tony Atkins
//
// MIT License

// One ROM user plugin: go into standby while the host is switched off.
//
// A One ROM powered by USB keeps serving when its host is off.  The host's CE,
// OE and address lines then read low, which selects the ROM, so One ROM drives
// its data pins into a host that has no power.
//
// This plugin goes into standby once USB power is present and every line One
// ROM reads to serve the ROM has been low for QUIET_MS.  It leaves standby as
// soon as any of those lines reads high, or USB power goes.  The first needs
// no delay: a host's supply takes far longer to come up than one pass of the
// loop.
//
// A powered host which holds all of those lines low for QUIET_MS looks the
// same as one which is off.  See README.md.

#include "plugin.h"

ORA_USER_PLUGIN(
    host_off_setup,
    host_off_loop,
    0, 1, 0, 0,     // Plugin version
    0, 8, 0         // Minimum One ROM firmware version required
);

// How long every line must stay low before standby
#define QUIET_MS    2000u

// How often the lines are looked at while serving.  In standby they are looked
// at on every pass.
#define SAMPLE_MS   10u

// More than any RP235x has.  ora_gpio_query refuses the ones it hasn't.
#define MAX_PINS    64u

static ora_gpio_query_fn_t gpio_query;
static ora_set_standby_fn_t set_standby;
static ora_get_metadata_uint_fn_t get_uint;
static ora_get_plugin_uptime_ms_fn_t uptime_ms;

// The GPIOs One ROM reads to serve the ROM
static uint64_t host_lines;
static uint8_t vbus_gpio;

// Set while One ROM is in a standby this plugin turned on.  Standby turned on
// by anything else is left alone.
static uint8_t ours;
static uint32_t quiet_since;
static uint32_t last_sample;

static uint8_t level(uint8_t gpio) {
    ora_gpio_info_t info = { .size = sizeof(info) };
    return (gpio_query(gpio, &info) == ORA_RESULT_OK) && info.level;
}

static uint8_t host_active(void) {
    for (uint8_t gpio = 0; gpio < MAX_PINS; gpio++) {
        if ((host_lines & (1ull << gpio)) && level(gpio)) {
            return 1;
        }
    }
    return 0;
}

void host_off_setup(
    ora_lookup_fn_t ora_lookup_fn,
    ora_plugin_type_t plugin_type,
    const ora_entry_args_t *entry_args
) {
    (void)plugin_type;
    (void)entry_args;

    gpio_query = ora_lookup_fn(ORA_ID_GPIO_QUERY);
    set_standby = ora_lookup_fn(ORA_ID_SET_STANDBY);
    get_uint = ora_lookup_fn(ORA_ID_GET_METADATA_UINT);
    uptime_ms = ora_lookup_fn(ORA_ID_GET_PLUGIN_UPTIME_MS);

    // Leaving host_lines empty leaves the plugin doing nothing
    host_lines = 0;
    ours = 0;
    quiet_since = 0;
    last_sample = 0;
    if (gpio_query == NULL || set_standby == NULL || get_uint == NULL ||
        uptime_ms == NULL) {
        return;
    }

    // Without a VBUS pin there is no telling that One ROM is powered by USB
    uint32_t vbus = 0;
    ora_gpio_info_t info = { .size = sizeof(info) };
    if (get_uint(ORA_METADATA_KEY_GPIO_VBUS, &vbus) != ORA_RESULT_OK ||
        vbus >= MAX_PINS ||
        gpio_query((uint8_t)vbus, &info) != ORA_RESULT_OK) {
        return;
    }
    vbus_gpio = (uint8_t)vbus;

    for (uint8_t gpio = 0; gpio < MAX_PINS; gpio++) {
        info.size = sizeof(info);
        if (gpio_query(gpio, &info) == ORA_RESULT_OK &&
            info.use == ORA_GPIO_USE_SERVING_READ) {
            host_lines |= 1ull << gpio;
        }
    }

    quiet_since = uptime_ms();
    last_sample = quiet_since;
}

static void host_off_poll(void) {
    if (host_lines == 0) {
        return;
    }

    uint32_t now = uptime_ms();
    if (!ours && (uint32_t)(now - last_sample) < SAMPLE_MS) {
        return;
    }
    last_sample = now;

    uint32_t flags = 0;
    if (get_uint(ORA_METADATA_KEY_FIRMWARE_FLAGS, &flags) != ORA_RESULT_OK) {
        return;
    }
    uint8_t standby = (flags & ORA_FIRMWARE_FLAG_STANDBY) != 0;

    // Something else turned our standby off
    if (ours && !standby) {
        ours = 0;
        quiet_since = now;
    }

    // Lines first, as they are what a waking host changes
    if (host_active() || !level(vbus_gpio)) {
        quiet_since = now;
        if (ours) {
            set_standby(0, 0);
            ours = 0;
        }
    } else if (standby) {
        // Already in standby, ours or not
        quiet_since = now;
    } else if ((uint32_t)(now - quiet_since) >= QUIET_MS) {
        set_standby(1, 0);
        ours = 1;
    }
}

void host_off_loop(void) {
    host_off_poll();

    // Hand control to a host test between passes.  Compiles to nothing on a
    // device.
    ORA_TEST_YIELD();
}
