/*
 * Merkt sich je Anschluss (USB, Bluetooth-Profil 1-5) das Betriebssystem und
 * gibt es an OSKey weiter. OSKey selbst kennt nur einen globalen Wert, der nach
 * jedem Neustart und Tiefschlaf wieder auf dem Standard steht.
 *
 * Reihenfolge: von Hand gesetzt > erkannt > Standard aus Kconfig.
 */
#define DT_DRV_COMPAT zmk_behavior_host_os

#include <string.h>
#include <drivers/behavior.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>
#include <zmk/behavior.h>
#include <zmk/endpoints.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <host_os.h>
#include <oskey/os_state.h>
#include "os_classify.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

ZMK_EVENT_IMPL(zmk_host_os_changed);

#define SLOTS 6

static struct {
    uint8_t manual[SLOTS];
    uint8_t detected[SLOTS];
} hosts = {
    .manual = {[0 ... SLOTS - 1] = HOST_UNKNOWN},
    .detected = {[0 ... SLOTS - 1] = HOST_UNKNOWN},
};
static uint8_t current;
static bool loaded = !IS_ENABLED(CONFIG_SETTINGS);

uint8_t host_os_get(void) { return current; }

static int current_slot(void) {
    const struct zmk_endpoint_instance ep = zmk_endpoints_selected();
    const int slot =
        ep.transport == ZMK_TRANSPORT_BLE ? HOST_SLOT_BLE(ep.ble.profile_index) : HOST_SLOT_USB;
    return CLAMP(slot, 0, SLOTS - 1);
}

static uint8_t default_os(void) {
    return IS_ENABLED(CONFIG_ZMK_OSKEY_DEFAULT_OS_MACOS)   ? HOST_MAC
           : IS_ENABLED(CONFIG_ZMK_OSKEY_DEFAULT_OS_LINUX) ? HOST_LIN
                                                           : HOST_WIN;
}

static void apply(void) {
    const int slot = current_slot();

    current = hosts.manual[slot] <= HOST_IOS     ? hosts.manual[slot]
              : hosts.detected[slot] <= HOST_IOS ? hosts.detected[slot]
                                                 : default_os();
    zmk_oskey_set_os(current == HOST_IOS ? OSKEY_OS_MACOS : current);
    LOG_INF("host os %d (slot %d, manual %d, detected %d)", current, slot, hosts.manual[slot],
            hosts.detected[slot]);
    raise_zmk_host_os_changed((struct zmk_host_os_changed){.os = current});
}

#if IS_ENABLED(CONFIG_SETTINGS)
static void save_handler(struct k_work *work) {
    settings_save_one("host_os/slots", &hosts, sizeof(hosts));
}
static K_WORK_DELAYABLE_DEFINE(save_work, save_handler);
#endif

static void save(void) {
#if IS_ENABLED(CONFIG_SETTINGS)
    k_work_reschedule(&save_work, K_MSEC(CONFIG_ZMK_SETTINGS_SAVE_DEBOUNCE));
#endif
}

void host_os_detected(int slot, uint8_t os) {
    if (slot < 0 || slot >= SLOTS || hosts.detected[slot] == os) {
        return;
    }
    /* Gekoppelte Geraete lesen beim Wiederverbinden oft nur noch einen Teil der
     * Merkmale. Bei Bluetooth zaehlt deshalb die erste Erkennung. */
    if (slot != HOST_SLOT_USB && hosts.detected[slot] != HOST_UNKNOWN) {
        return;
    }
    hosts.detected[slot] = os;
    save();
    apply();
}

static void restart_detection(int slot) {
    hosts.manual[slot] = HOST_UNKNOWN;
    hosts.detected[slot] = HOST_UNKNOWN;
#if IS_ENABLED(CONFIG_LILY58_OS_DETECT_BLE)
    if (slot != HOST_SLOT_USB && slot - 1 < ZMK_BLE_PROFILE_COUNT) {
        os_detect_ble_restart(slot - 1);
    }
#endif
    save();
}

/* Geloeschte Kopplung: das naechste Geraet auf diesem Profil faengt neu an. */
static void forget_cleared_profiles(void) {
#if IS_ENABLED(CONFIG_ZMK_BLE)
    static bool bonded[ZMK_BLE_PROFILE_COUNT];

    for (int i = 0; i < MIN(ZMK_BLE_PROFILE_COUNT, SLOTS - 1); i++) {
        const bool now = !zmk_ble_profile_is_open(i);
        if (bonded[i] && !now) {
            restart_detection(HOST_SLOT_BLE(i));
        }
        bonded[i] = now;
    }
#endif
}

#if IS_ENABLED(CONFIG_SETTINGS)
static int host_os_set(const char *name, size_t len, settings_read_cb read_cb, void *cb_arg) {
    if (strcmp(name, "slots") != 0 || len != sizeof(hosts)) {
        return -EINVAL;
    }
    const int rc = read_cb(cb_arg, &hosts, sizeof(hosts));
    return rc < 0 ? rc : 0;
}

static int host_os_commit(void) {
    loaded = true;
    forget_cleared_profiles();
    apply();
    return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(host_os, "host_os", NULL, host_os_set, host_os_commit, NULL);
#endif

static int host_os_listener(const zmk_event_t *eh) {
    if (loaded) {
        forget_cleared_profiles();
        apply();
    }
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(host_os, host_os_listener);
ZMK_SUBSCRIPTION(host_os, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(host_os, zmk_ble_active_profile_changed);
#endif

static int on_pressed(struct zmk_behavior_binding *binding,
                      struct zmk_behavior_binding_event event) {
    const int slot = current_slot();

    if (binding->param1 == HOST_AUTO) {
        restart_detection(slot);
    } else if (binding->param1 <= HOST_IOS) {
        hosts.manual[slot] = binding->param1;
        save();
    } else {
        return -EINVAL;
    }
    apply();
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_released(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api api = {
    .binding_pressed = on_pressed,
    .binding_released = on_released,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &api);
