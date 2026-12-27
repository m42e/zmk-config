/*
 * Replaces the WPM field on the nice!view status screen with two rows: the
 * operating system on top, the WPM graph at half height below. The original widget
 * still draws everything else; --wrap hooks into its creation to add this field.
 */
#include <stdio.h>
#include <zephyr/kernel.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/wpm_state_changed.h>
#include <zmk/wpm.h>
#include <host_os.h>

#include "status.h" /* nice_view: Widget, Farben, rotate_canvas() */

#define FIELD_TOP 21
#define FIELD_HEIGHT 42
#define TITLE_HEIGHT 19
#define SAMPLES 10

static lv_obj_t *canvas;
static lv_color_t cbuf[CANVAS_SIZE * CANVAS_SIZE];
static uint8_t wpm[SAMPLES];
static uint8_t os;

static const char *const names[] = {
    [HOST_WIN] = "Windows",
    [HOST_MAC] = "macOS",
    [HOST_LIN] = "Linux",
    [HOST_IOS] = "iOS",
};

static void draw(void) {
    if (canvas == NULL) {
        return;
    }

    lv_draw_rect_dsc_t bg, fg;
    init_rect_dsc(&bg, LVGL_BACKGROUND);
    init_rect_dsc(&fg, LVGL_FOREGROUND);
    lv_draw_label_dsc_t title, number;
    init_label_dsc(&title, LVGL_BACKGROUND, &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER);
    init_label_dsc(&number, LVGL_FOREGROUND, &lv_font_unscii_8, LV_TEXT_ALIGN_RIGHT);
    lv_draw_line_dsc_t line;
    init_line_dsc(&line, LVGL_FOREGROUND, 1);

    lv_canvas_draw_rect(canvas, 0, 0, CANVAS_SIZE, FIELD_HEIGHT, &fg);
    lv_canvas_draw_rect(canvas, 1, TITLE_HEIGHT, CANVAS_SIZE - 2, FIELD_HEIGHT - TITLE_HEIGHT - 1,
                        &bg);
    lv_canvas_draw_text(canvas, 0, 2, CANVAS_SIZE, &title, names[os]);

    int min = 255, max = 0;
    for (int i = 0; i < SAMPLES; i++) {
        min = MIN(min, wpm[i]);
        max = MAX(max, wpm[i]);
    }
    const int range = MAX(max - min, 1);
    lv_point_t points[SAMPLES];
    for (int i = 0; i < SAMPLES; i++) {
        points[i].x = 3 + i * 4;
        points[i].y = FIELD_HEIGHT - 4 - (wpm[i] - min) * 16 / range;
    }
    lv_canvas_draw_line(canvas, points, SAMPLES, &line);

    char text[5];
    snprintf(text, sizeof(text), "%d", wpm[SAMPLES - 1]);
    lv_canvas_draw_text(canvas, 40, 27, 25, &number, text);

    rotate_canvas(canvas, cbuf);
}

struct os_state {
    uint8_t os;
};
static struct os_state os_get_state(const zmk_event_t *eh) {
    return (struct os_state){.os = host_os_get()};
}
static void os_update(struct os_state state) {
    os = state.os;
    draw();
}
ZMK_DISPLAY_WIDGET_LISTENER(host_os_widget, struct os_state, os_update, os_get_state)
ZMK_SUBSCRIPTION(host_os_widget, zmk_host_os_changed);

struct host_wpm_state {
    uint8_t wpm;
};
static struct host_wpm_state host_wpm_get_state(const zmk_event_t *eh) {
    return (struct host_wpm_state){.wpm = zmk_wpm_get_state()};
}
static void host_wpm_update(struct host_wpm_state state) {
    memmove(wpm, wpm + 1, SAMPLES - 1);
    wpm[SAMPLES - 1] = state.wpm;
    draw();
}
ZMK_DISPLAY_WIDGET_LISTENER(host_wpm_widget, struct host_wpm_state, host_wpm_update,
                            host_wpm_get_state)
ZMK_SUBSCRIPTION(host_wpm_widget, zmk_wpm_state_changed);

int __real_zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent);

int __wrap_zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
    const int rc = __real_zmk_widget_status_init(widget, parent);

    /* The display is rotated by 90 degrees: "top" is at the right edge. */
    lv_obj_t *field = lv_obj_create(widget->obj);
    lv_obj_remove_style_all(field);
    lv_obj_clear_flag(field, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(field, FIELD_HEIGHT, CANVAS_SIZE);
    lv_obj_align(field, LV_ALIGN_TOP_RIGHT, -FIELD_TOP, 0);

    canvas = lv_canvas_create(field);
    lv_obj_align(canvas, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_canvas_set_buffer(canvas, cbuf, CANVAS_SIZE, CANVAS_SIZE, LV_IMG_CF_TRUE_COLOR);

    host_os_widget_init();
    host_wpm_widget_init();
    return rc;
}
