/*
 * Erkennt das Betriebssystem daran, wie es beim Einstecken die USB-Deskriptoren
 * liest. Beobachtet nur, die Antworten bleiben unveraendert.
 * Abgeleitet von cormoran/zmk-feature-os-detection (MIT, LICENSE.os-detection).
 */
#include <string.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/usb/bos.h>
#include <zephyr/usb/usb_device.h>
#include <host_os.h>
#include "os_classify.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

/*
 * CONFIG_USB_DEVICE_BOS laesst den Host nach dem BOS-Deskriptor fragen. Zephyr
 * liefert ihn ohne registrierte Faehigkeit ungueltig aus, und Windows bricht
 * dann die Einrichtung ab. Deshalb die neutrale Angabe "kein LPM".
 */
USB_DEVICE_BOS_DESC_DEFINE_CAP struct usb_bos_capability_lpm bos_cap_lpm = {
    .bLength = sizeof(struct usb_bos_capability_lpm),
    .bDescriptorType = USB_DESC_DEVICE_CAPABILITY,
    .bDevCapabilityType = USB_BOS_CAPABILITY_EXTENSION,
    .bmAttributes = 0,
};

static int bos_init(void) {
    usb_bos_register_cap((void *)&bos_cap_lpm);
    return 0;
}
SYS_INIT(bos_init, POST_KERNEL, 0);

static struct usb_fingerprint fp;

static void settle_handler(struct k_work *work) {
    const uint8_t os = classify_usb(&fp);
    LOG_INF("usb fingerprint 255=%d 2=%d other=%d bos=%d -> os %d", fp.strings_255, fp.strings_2,
            fp.strings_other, fp.bos_length, os);
    if (os != HOST_UNKNOWN) {
        host_os_detected(HOST_SLOT_USB, os);
    }
}
static K_WORK_DELAYABLE_DEFINE(settle_work, settle_handler);

int __real_usb_handle_bos(struct usb_setup_packet *setup, int32_t *len, uint8_t **data);

int __wrap_usb_handle_bos(struct usb_setup_packet *setup, int32_t *len, uint8_t **data) {
    if (setup->bRequest == USB_SREQ_SET_ADDRESS) {
        memset(&fp, 0, sizeof(fp)); /* neue Einrichtung beginnt */
    } else if (setup->bRequest == USB_SREQ_GET_DESCRIPTOR && usb_reqtype_is_to_host(setup)) {
        const uint8_t type = USB_GET_DESCRIPTOR_TYPE(setup->wValue);

        if (type == USB_DESC_STRING) {
            uint8_t *count = setup->wLength == 255 ? &fp.strings_255
                             : setup->wLength == 2 ? &fp.strings_2
                                                   : &fp.strings_other;
            *count = MIN(*count + 1, UINT8_MAX);
        } else if (type == USB_DESC_BOS) {
            fp.bos_length = setup->wLength;
        }
        if (type == USB_DESC_STRING || type == USB_DESC_BOS) {
            k_work_reschedule(&settle_work, K_MSEC(200));
        }
    }
    return __real_usb_handle_bos(setup, len, data);
}
