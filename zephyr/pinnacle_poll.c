/* The controller sets SW_DR even when no edge reaches the nice!nano.
 * Share the pinned Cirque driver's work item with the hardware interrupt.
 * Only the driver reads, acknowledges and reports movement packets. */
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zmk/activity.h>
#include "input_pinnacle.h"

#define PAD DT_NODELABEL(glidepoint)
static const struct i2c_dt_spec bus = I2C_DT_SPEC_GET(PAD);

#ifdef CONFIG_ZMK_USB_LOGGING
void cirque_diag_poll(uint8_t status, bool failed, bool submitted);
#endif

#ifdef LILY58CIRQUE_DR_TEST
bool cirque_dr_test_hold(uint8_t status, bool failed);
#endif

static void poll_pad(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(poll_work, poll_pad);

static void poll_pad(struct k_work *work) {
    static int64_t active_until;
    int64_t now = k_uptime_get();
    uint8_t status = 0;
    int rc = i2c_reg_read_byte_dt(&bus, PINNACLE_READ | PINNACLE_STATUS1, &status);
    bool failed = rc != 0 || status == 0xff;
    bool pending = !failed && (status & PINNACLE_STATUS1_SW_DR);

#ifdef LILY58CIRQUE_DR_TEST
    if (cirque_dr_test_hold(status, failed)) {
        k_work_reschedule(&poll_work, K_MSEC(50));
        return;
    }
#endif
    if (pending) {
        /* Same two operations as pinnacle_gpio_cb in cirque-input-module
         * 7eaf1286. in_int tells the driver to clear STATUS1 after reading. */
        struct pinnacle_data *data = DEVICE_DT_GET(PAD)->data;
        data->in_int = true;
        rc = k_work_submit(&data->work);
        failed = rc < 0;
        active_until = now + 500;
    }
#ifdef CONFIG_ZMK_USB_LOGGING
    cirque_diag_poll(status, failed, pending && rc > 0);
#endif

    int delay_ms = now < active_until ? 12 : 60;
    if (zmk_activity_get_state() == ZMK_ACTIVITY_IDLE) {
        delay_ms = 150;
    }
    k_work_reschedule(&poll_work, K_MSEC(failed ? 500 : delay_ms));
}

static int start_poll(void) {
    if (device_is_ready(DEVICE_DT_GET(PAD)) && device_is_ready(bus.bus)) {
        k_work_schedule(&poll_work, K_MSEC(100));
    }
    return 0;
}

SYS_INIT(start_poll, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
