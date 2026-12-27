/*
 * Detection patterns from https://github.com/cormoran/zmk-feature-os-detection
 * (commit 3052679), Copyright (c) 2026 cormoran, Copyright (c) 2024 The ZMK
 * Contributors, MIT license, see LICENSE.os-detection. The patterns there are
 * based on captures from real devices (docs/fingerprints.md).
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <dt-bindings/host_os.h>

#define HOST_UNKNOWN 0xFF

struct usb_fingerprint {
    uint8_t strings_255;   /* string descriptor read directly with 255 bytes */
    uint8_t strings_2;     /* only the 2-byte header first */
    uint8_t strings_other; /* then at its actual length */
    uint16_t bos_length;   /* 0 = BOS not read */
};

static inline uint8_t classify_usb(const struct usb_fingerprint *fp) {
    if (fp->strings_2 && fp->strings_other) {
        return HOST_MAC; /* also iOS: identical USB stack */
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
        return HOST_WIN; /* desktop Linux reads the same and cannot be told apart */
    }
    if (fp->report_map && fp->hid_info && !fp->appearance) {
        return HOST_LIN; /* Android */
    }
    if (fp->report_map || fp->hid_info) {
        return HOST_MAC; /* also iOS */
    }
    return HOST_UNKNOWN;
}
