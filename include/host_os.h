#pragma once

#include <stdint.h>
#include <zmk/event_manager.h>
#include <dt-bindings/host_os.h>

#define HOST_SLOT_USB 0
#define HOST_SLOT_BLE(profile) (1 + (profile))

struct zmk_host_os_changed {
    uint8_t os;
};
ZMK_EVENT_DECLARE(zmk_host_os_changed);

/* HOST_* des gerade benutzten Anschlusses (USB oder Bluetooth-Profil). */
uint8_t host_os_get(void);

/* Meldung der Erkennung fuer einen Anschluss. */
void host_os_detected(int slot, uint8_t os);
void os_detect_ble_restart(int profile);
