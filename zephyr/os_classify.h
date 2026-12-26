/*
 * Erkennungsmuster aus https://github.com/cormoran/zmk-feature-os-detection
 * (Commit 3052679), Copyright (c) 2026 cormoran, Copyright (c) 2024 The ZMK
 * Contributors, MIT-Lizenz, siehe LICENSE.os-detection. Die Muster beruhen dort
 * auf Mitschnitten echter Geraete (docs/fingerprints.md).
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <dt-bindings/host_os.h>

#define HOST_UNKNOWN 0xFF

struct usb_fingerprint {
    uint8_t strings_255;   /* String-Deskriptor direkt mit 255 Byte gelesen */
    uint8_t strings_2;     /* erst nur die 2 Byte Kopf */
    uint8_t strings_other; /* danach in tatsaechlicher Laenge */
    uint16_t bos_length;   /* 0 = BOS nicht gelesen */
};

static inline uint8_t classify_usb(const struct usb_fingerprint *fp) {
    if (fp->strings_2 && fp->strings_other) {
        return HOST_MAC; /* auch iOS: identischer USB-Stack */
    }
    if (fp->bos_length == 255) {
        return HOST_WIN;
    }
    if (fp->strings_255 && !fp->strings_2) {
        return HOST_LIN;
    }
    return HOST_UNKNOWN;
}

struct ble_fingerprint {
    bool report_map, hid_info, pnp_id, appearance;
};

static inline uint8_t classify_ble(const struct ble_fingerprint *fp) {
    if (fp->pnp_id && fp->appearance) {
        return HOST_WIN; /* Desktop-Linux liest dasselbe und ist nicht zu unterscheiden */
    }
    if (fp->report_map && fp->hid_info && !fp->appearance) {
        return HOST_LIN; /* Android */
    }
    if (fp->report_map || fp->hid_info) {
        return HOST_MAC; /* auch iOS */
    }
    return HOST_UNKNOWN;
}
