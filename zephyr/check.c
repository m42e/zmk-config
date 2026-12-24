/* Compile-time checks against Zephyr's resolved devicetree and Kconfig. */
#include <zephyr/devicetree.h>
#include <zephyr/devicetree/gpio.h>
#include <zephyr/dt-bindings/pinctrl/nrf-pinctrl.h>
#include <zephyr/sys/util.h>

#define SPLIT_NODE DT_NODELABEL(glidepoint_split)
#define LISTENER DT_NODELABEL(glidepoint_listener)

BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_POINTING) && IS_ENABLED(CONFIG_ZMK_SPLIT_BLE));
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_INPUT_SPLIT) && DT_REG_ADDR(SPLIT_NODE) == 0);

#ifdef CONFIG_SHIELD_LILY58CIRQUE_RIGHT
#include <dt-bindings/zmk/input_transform.h>
#define PAD DT_NODELABEL(glidepoint)
#define BUS DT_NODELABEL(pro_micro_i2c)
#define PINS DT_CHILD(DT_PHANDLE(BUS, pinctrl_0), group1)

BUILD_ASSERT(DT_NODE_HAS_STATUS(PAD, okay) && DT_NODE_HAS_COMPAT(PAD, cirque_pinnacle),
             "Right shield requires an enabled Cirque Pinnacle");
BUILD_ASSERT(IS_ENABLED(CONFIG_INPUT_PINNACLE) && IS_ENABLED(CONFIG_I2C));
BUILD_ASSERT(DT_SAME_NODE(DT_BUS(PAD), BUS) && DT_REG_ADDR(PAD) == 0x2a);
BUILD_ASSERT(DT_PROP(BUS, clock_frequency) == 100000);
BUILD_ASSERT(DT_PROP_BY_IDX(PINS, psels, 0) == NRF_PSEL(TWIM_SDA, 0, 17));
BUILD_ASSERT(DT_PROP_BY_IDX(PINS, psels, 1) == NRF_PSEL(TWIM_SCL, 0, 20));
BUILD_ASSERT(DT_SAME_NODE(DT_GPIO_CTLR(PAD, dr_gpios), DT_NODELABEL(gpio0)) &&
             DT_GPIO_PIN(PAD, dr_gpios) == 6 && DT_GPIO_FLAGS(PAD, dr_gpios) == 0);
BUILD_ASSERT(!DT_NODE_HAS_STATUS(DT_NODELABEL(uart0), okay) &&
             !DT_NODE_HAS_STATUS(DT_NODELABEL(spi3), okay));
BUILD_ASSERT(!IS_ENABLED(CONFIG_ZMK_DISPLAY) && !IS_ENABLED(CONFIG_SSD1306) &&
             !IS_ENABLED(CONFIG_SPI) && !IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW));
BUILD_ASSERT(!IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL) && !DT_NODE_HAS_STATUS(LISTENER, okay));
BUILD_ASSERT(DT_SAME_NODE(DT_PHANDLE(SPLIT_NODE, device), PAD));
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_INPUT_PROCESSOR_TRANSFORM) &&
             DT_SAME_NODE(DT_PHANDLE_BY_IDX(SPLIT_NODE, input_processors, 0),
                          DT_NODELABEL(zip_xy_transform)) &&
             DT_PHA_BY_IDX(SPLIT_NODE, input_processors, 0, param1) ==
                 (INPUT_TRANSFORM_XY_SWAP | INPUT_TRANSFORM_X_INVERT | INPUT_TRANSFORM_Y_INVERT),
             "Check the mounted Cirque orientation before changing the axis transform");
#else
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL) && IS_ENABLED(CONFIG_ZMK_USB) &&
             IS_ENABLED(CONFIG_ZMK_BLE) && IS_ENABLED(CONFIG_ZMK_INPUT_LISTENER));
BUILD_ASSERT(DT_NODE_HAS_STATUS(LISTENER, okay) &&
             DT_SAME_NODE(DT_PHANDLE(LISTENER, device), SPLIT_NODE));
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_DISPLAY) && !IS_ENABLED(CONFIG_INPUT_PINNACLE) &&
             DT_SAME_NODE(DT_CHOSEN(zephyr_display), DT_NODELABEL(nice_view)));
#endif
