/* Only linked on the right with zmk-usb-logging. */
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zmk/split/peripheral.h>

LOG_MODULE_REGISTER(cirque_diag, LOG_LEVEL_INF);

#define PAD DT_NODELABEL(glidepoint)
static const struct i2c_dt_spec pad = I2C_DT_SPEC_GET(PAD);
static const struct gpio_dt_spec dr = GPIO_DT_SPEC_GET(PAD, dr_gpios);

/* Count edges without changing the interrupt mode set by the driver. */
static struct gpio_callback dr_observer;
static atomic_t edges;
static atomic_t split_events;

static void count_edge(const struct device *port, struct gpio_callback *cb, uint32_t pins) {
    atomic_inc(&edges);
}

void cirque_diag_poll(uint8_t status, bool failed, bool submitted) {
    static int64_t next_log;
    static unsigned int queued, errors;
    queued += submitted;
    errors += failed;
    int64_t now = k_uptime_get();
    if (now >= next_log) {
        LOG_INF("poll STATUS1=0x%02x DR=%d edges=%d queued=%u split=%d errors=%u",
                status, gpio_pin_get_raw(dr.port, dr.pin), (int)atomic_get(&edges),
                queued, (int)atomic_get(&split_events), errors);
        next_log = now + 1000;
    }
}

static void probe(struct k_work *work) {
    bool bus_ready = device_is_ready(pad.bus);
    bool ready = device_is_ready(DEVICE_DT_GET(PAD));
    int level = gpio_is_ready_dt(&dr) ? gpio_pin_get_raw(dr.port, dr.pin) : -ENODEV;

    LOG_INF("I2C ready=%d Pinnacle ready=%d DR=%d", bus_ready, ready, level);
    LOG_INF("Pinnacle init_res=%u", DEVICE_DT_GET(PAD)->state->init_res);
    if (bus_ready) {
        /* Same non-destructive FW_ID read as the driver's init (RAP read | 0x00). */
        uint8_t id[2];
        int rc = i2c_burst_read_dt(&pad, 0xa0, id, sizeof(id));
        if (rc) {
            LOG_ERR("0x2a FW_ID read failed: %d", rc);
        } else {
            LOG_INF("0x2a FW_ID=0x%02x version=0x%02x", id[0], id[1]);
#ifdef CONFIG_SHIELD_CIRQUE_SOFTTAP
            uint8_t regs[4];
            rc = i2c_burst_read_dt(&pad, 0xa2, regs, sizeof(regs));
            if (!rc) {
                LOG_INF("STATUS1=0x%02x SYS_CFG=0x%02x FEED_CFG1=0x%02x FEED_CFG2=0x%02x",
                        regs[0], regs[1], regs[2], regs[3]);
            }
#else
            uint8_t regs[3];
            rc = i2c_burst_read_dt(&pad, 0xa2, regs, sizeof(regs));
            if (!rc) {
                LOG_INF("STATUS1=0x%02x SYS_CFG=0x%02x FEED_CFG1=0x%02x",
                        regs[0], regs[1], regs[2]);
            }
#endif
        }
    }
}

K_WORK_DELAYABLE_DEFINE(probe_work, probe);

static int start_probe(void) {
    /* On init failure the driver may not have configured DR as an input. */
    if (!device_is_ready(DEVICE_DT_GET(PAD)) && gpio_is_ready_dt(&dr)) {
        gpio_pin_configure_dt(&dr, GPIO_INPUT);
    }
    if (device_is_ready(DEVICE_DT_GET(PAD)) && gpio_is_ready_dt(&dr)) {
        gpio_init_callback(&dr_observer, count_edge, BIT(dr.pin));
        int rc = gpio_add_callback(dr.port, &dr_observer);
        if (rc) {
            LOG_ERR("DR observer failed: %d", rc);
        }
    }
    k_work_schedule(&probe_work, K_SECONDS(10));
    return 0;
}

SYS_INIT(start_probe, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

/* Observe ZMK's actual input and BLE return code without resending the event. */
int __real_zmk_split_peripheral_report_event(const struct zmk_split_transport_peripheral_event *ev);

int __wrap_zmk_split_peripheral_report_event(const struct zmk_split_transport_peripheral_event *ev) {
    int rc = __real_zmk_split_peripheral_report_event(ev);
    if (ev->type == ZMK_SPLIT_TRANSPORT_PERIPHERAL_EVENT_TYPE_INPUT_EVENT) {
        atomic_inc(&split_events);
        const __typeof__(ev->data.input_event) input = ev->data.input_event;
#ifdef CONFIG_SHIELD_CIRQUE_SOFTTAP
        if (input.type == INPUT_EV_REL && !rc) {
            return rc;
        }
#endif
        LOG_INF("split id=%u type=%u code=%u value=%d sync=%u rc=%d",
                input.reg, input.type, input.code, input.value, input.sync, rc);
    }
    return rc;
}
