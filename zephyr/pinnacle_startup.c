/* nice!nano v2 enables external power at POST_KERNEL 81. Wait for an
 * actual response before the Pinnacle driver's one-shot initialization. */
#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(cirque_startup, LOG_LEVEL_INF);

#define PAD_WAIT_PRIORITY 89
BUILD_ASSERT(CONFIG_I2C_INIT_PRIORITY < PAD_WAIT_PRIORITY &&
             PAD_WAIT_PRIORITY < CONFIG_INPUT_PINNACLE_INIT_PRIORITY);

static int wait_for_pinnacle(void) {
    const struct i2c_dt_spec pad = I2C_DT_SPEC_GET(DT_NODELABEL(glidepoint));
    if (!device_is_ready(pad.bus)) {
        LOG_ERR("I2C unavailable before Pinnacle init");
        return 0;
    }

    /* RAP read of FW_ID and FW_VER. Never prevent keyboard startup if absent. */
    uint8_t id[2];
    int64_t deadline = k_uptime_get() + 500;
    int rc;
    for (int attempt = 1; ; attempt++) {
        rc = i2c_burst_read_dt(&pad, 0xa0, id, sizeof(id));
        if (!rc && id[0] != 0xff && id[0] != 0) {
            LOG_INF("Before init: attempt=%d FW_ID=0x%02x version=0x%02x", attempt, id[0], id[1]);
            return 0;
        }
        if (k_uptime_get() >= deadline) {
            break;
        }
        k_msleep(25);
    }
    LOG_WRN("No valid FW_ID before init, last I2C rc=%d", rc);
    return 0;
}

SYS_INIT(wait_for_pinnacle, POST_KERNEL, PAD_WAIT_PRIORITY);
