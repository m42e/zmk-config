/*
 * Erkennt das Betriebssystem daran, welche Bluetooth-Merkmale es nach dem
 * Koppeln liest. Beobachtet nur, jede Leseanfrage laeuft normal weiter.
 * Abgeleitet von cormoran/zmk-feature-os-detection (MIT, LICENSE.os-detection).
 * Das Original braucht bt_gatt_authorization_cb_register() aus neuerem Zephyr.
 * In Zephyr 3.5 (ZMK v0.3) ruft ATT an derselben Stelle bt_gatt_check_perm() auf.
 */
#include <string.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zmk/ble.h>
#include <host_os.h>
#include "os_classify.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define SETTLE_MS 1000

static struct profile {
    struct k_work_delayable work;
    struct ble_fingerprint fp;
    bool settled;
} profiles[ZMK_BLE_PROFILE_COUNT];

static struct profile *profile_for(struct bt_conn *conn) {
    const int i = conn ? zmk_ble_profile_index(bt_conn_get_dst(conn)) : -1;
    return i >= 0 && i < ZMK_BLE_PROFILE_COUNT ? &profiles[i] : NULL;
}

static void settle_handler(struct k_work *work) {
    struct profile *p = CONTAINER_OF(k_work_delayable_from_work(work), struct profile, work);
    const uint8_t os = classify_ble(&p->fp);
    const int index = p - profiles;

    p->settled = true;
    LOG_INF("ble fingerprint profile=%d map=%d info=%d pnp=%d appearance=%d -> os %d", index,
            p->fp.report_map, p->fp.hid_info, p->fp.pnp_id, p->fp.appearance, os);
    if (os != HOST_UNKNOWN) {
        host_os_detected(HOST_SLOT_BLE(index), os);
    }
}

static void restart(struct profile *p) {
    k_work_cancel_delayable(&p->work);
    memset(&p->fp, 0, sizeof(p->fp));
    p->settled = false;
}

void os_detect_ble_restart(int index) { restart(&profiles[index]); }

static void observe(struct bt_conn *conn, const struct bt_gatt_attr *attr) {
    struct profile *p = profile_for(conn);

    if (!p || p->settled) {
        return;
    }
    if (bt_uuid_cmp(attr->uuid, BT_UUID_HIDS_REPORT_MAP) == 0) {
        p->fp.report_map = true;
    } else if (bt_uuid_cmp(attr->uuid, BT_UUID_HIDS_INFO) == 0) {
        p->fp.hid_info = true;
    } else if (bt_uuid_cmp(attr->uuid, BT_UUID_DIS_PNP_ID) == 0) {
        p->fp.pnp_id = true;
    } else if (bt_uuid_cmp(attr->uuid, BT_UUID_GAP_APPEARANCE) == 0) {
        p->fp.appearance = true;
    } else {
        return; /* z. B. Akkustand, wird staendig abgefragt */
    }
    k_work_reschedule(&p->work, K_MSEC(SETTLE_MS));
}

uint8_t __real_bt_gatt_check_perm(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                                  uint16_t mask);

uint8_t __wrap_bt_gatt_check_perm(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                                  uint16_t mask) {
    const uint8_t err = __real_bt_gatt_check_perm(conn, attr, mask);

    if (!err && (mask & BT_GATT_PERM_READ)) {
        observe(conn, attr);
    }
    return err;
}

static void connected(struct bt_conn *conn, uint8_t err) {
    struct profile *p = err ? NULL : profile_for(conn);
    if (p) {
        restart(p);
    }
}

static void disconnected(struct bt_conn *conn, uint8_t reason) {
    struct profile *p = profile_for(conn);
    if (p) {
        k_work_cancel_delayable(&p->work);
    }
}

static struct bt_conn_cb conn_cb = {.connected = connected, .disconnected = disconnected};

static int os_detect_ble_init(void) {
    for (int i = 0; i < ZMK_BLE_PROFILE_COUNT; i++) {
        k_work_init_delayable(&profiles[i].work, settle_handler);
    }
    bt_conn_cb_register(&conn_cb);
    return 0;
}
SYS_INIT(os_detect_ble_init, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT);
