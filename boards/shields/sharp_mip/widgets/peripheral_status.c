/*
 *
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 */

#include <zephyr/kernel.h>
#include <stdio.h>

#include <zephyr/random/random.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/battery.h>
#include <zmk/display.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/split/bluetooth/peripheral.h>
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/usb.h>
#include <zmk/ble.h>

#include <zmk/lsync.h>

#include "peripheral_status.h"

#ifdef CONFIG_BOARD_CORNE_CHOC_PRO_RIGHT
LV_IMG_DECLARE(itachi);
#endif

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct peripheral_status_state {
    bool connected;
};

static void draw_top(lv_obj_t *widget, lv_color_t cbuf[], const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 0);

    lv_draw_label_dsc_t label_dsc;
    init_label_dsc(&label_dsc, LVGL_FOREGROUND, &lv_font_montserrat_16, LV_TEXT_ALIGN_RIGHT);
    lv_draw_rect_dsc_t rect_black_dsc;
    init_rect_dsc(&rect_black_dsc, LVGL_BACKGROUND);

    // Fill background
    lv_canvas_draw_rect(canvas, 0, 0, CANVAS_SIZE, CANVAS_SIZE, &rect_black_dsc);

    // Draw battery
    draw_battery(canvas, state);

    // Draw output status
    lv_canvas_draw_text(canvas, 0, 0, CANVAS_SIZE, &label_dsc,
                        state->connected ? LV_SYMBOL_WIFI : LV_SYMBOL_CLOSE);

    // Draw the exact battery level, so drain can be measured
    char battery_text[6];
    snprintf(battery_text, sizeof(battery_text), "%u%%", state->battery);
    lv_draw_label_dsc_t battery_dsc;
    init_label_dsc(&battery_dsc, LVGL_FOREGROUND, &lv_font_montserrat_14, LV_TEXT_ALIGN_LEFT);
    lv_canvas_draw_text(canvas, 0, 18, CANVAS_SIZE, &battery_dsc, battery_text);

    // Rotate canvas
    rotate_canvas(canvas, cbuf);
}

static void set_battery_status(struct zmk_widget_status *widget,
                               struct battery_status_state state) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    widget->state.charging = state.usb_present;
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

    widget->state.battery = state.level;

    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void battery_status_update_cb(struct battery_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_battery_status(widget, state); }
}

static struct battery_status_state battery_status_get_state(const zmk_event_t *eh) {
    return (struct battery_status_state){
        .level = zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .usb_present = zmk_usb_is_powered(),
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_battery_status, struct battery_status_state,
                            battery_status_update_cb, battery_status_get_state)

ZMK_SUBSCRIPTION(widget_battery_status, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_usb_conn_state_changed);
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

static struct peripheral_status_state get_state(const zmk_event_t *_eh) {
    return (struct peripheral_status_state){.connected = zmk_split_bt_peripheral_is_connected()};
}

static void set_connection_status(struct zmk_widget_status *widget,
                                  struct peripheral_status_state state) {
    widget->state.connected = state.connected;

    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void output_status_update_cb(struct peripheral_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_connection_status(widget, state); }
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_peripheral_status, struct peripheral_status_state,
                            output_status_update_cb, get_state)
ZMK_SUBSCRIPTION(widget_peripheral_status, zmk_split_peripheral_status_changed);

#ifdef CONFIG_SHARP_MIP_ROTATE_180 // sets positions for default and flipped canvases
int top_pos = 0;
#else
int top_pos = 92;
#endif

#ifndef CONFIG_BOARD_CORNE_CHOC_PRO_RIGHT

struct layer_status_state {
    uint8_t layer;
};

static const char *const layer_names[] = {"QWERTY", "NUMBER", "SYMBOL", "GAMING",
                                          "AERO",   "EXTRA3", "EXTRA4", "EXTRA5", "EXTRA6"};

static void draw_layer(struct zmk_widget_status *widget, uint8_t layer) {
    lv_obj_t *canvas = widget->layer_canvas;

    lv_draw_rect_dsc_t bg_dsc;
    init_rect_dsc(&bg_dsc, LVGL_BACKGROUND);
    lv_canvas_draw_rect(canvas, 0, 0, CANVAS_SIZE, CANVAS_SIZE, &bg_dsc);

    lv_draw_label_dsc_t label_dsc;
    init_label_dsc(&label_dsc, LVGL_FOREGROUND, &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER);

    const char *text = layer < ARRAY_SIZE(layer_names) ? layer_names[layer] : "?";
    lv_canvas_draw_text(canvas, 0, 0, CANVAS_SIZE, &label_dsc, text);

    rotate_canvas(canvas, widget->cbuf_layer);
}

static void set_layer(struct zmk_widget_status *widget, struct layer_status_state state) {
    /* Redrawing the panel is the expensive part; skip it when nothing changed. */
    if (widget->layer == state.layer) {
        return;
    }

    widget->layer = state.layer;
    draw_layer(widget, state.layer);
}

static void layer_update_cb(struct layer_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_layer(widget, state); }
}

static struct layer_status_state layer_get_state(const zmk_event_t *eh) {
    /* The display listener calls this with a NULL event during init. */
    if (eh == NULL) {
        return (struct layer_status_state){.layer = 0};
    }

    const struct zmk_lsync_state_changed *ev = as_zmk_lsync_state_changed(eh);
    return (struct layer_status_state){.layer = ev ? ev->layer : 0};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_layer, struct layer_status_state, layer_update_cb,
                            layer_get_state)
ZMK_SUBSCRIPTION(widget_layer, zmk_lsync_state_changed);

#endif /* CONFIG_BOARD_CORNE_CHOC_PRO_RIGHT */

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_set_size(widget->obj, 160, 68);
    lv_obj_t *top = lv_canvas_create(widget->obj);
    lv_obj_align(top, LV_ALIGN_TOP_LEFT, top_pos, 0);
    lv_canvas_set_buffer(top, widget->cbuf, CANVAS_SIZE, CANVAS_SIZE, LV_IMG_CF_TRUE_COLOR);

#ifdef CONFIG_BOARD_CORNE_CHOC_PRO_RIGHT
    lv_obj_t *art = lv_img_create(widget->obj);
    lv_img_set_src(art, &itachi);
    lv_obj_align(art, LV_ALIGN_TOP_LEFT, 0, 0);
#else
    widget->layer_canvas = lv_canvas_create(widget->obj);
    lv_obj_align(widget->layer_canvas, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_canvas_set_buffer(widget->layer_canvas, widget->cbuf_layer, CANVAS_SIZE, CANVAS_SIZE,
                         LV_IMG_CF_TRUE_COLOR);
    widget->layer = 0xFF;
    set_layer(widget, (struct layer_status_state){.layer = 0});
#endif

    sys_slist_append(&widgets, &widget->node);
    widget_battery_status_init();
    widget_peripheral_status_init();
#ifndef CONFIG_BOARD_CORNE_CHOC_PRO_RIGHT
    widget_layer_init();
#endif

    return 0;
}

lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }
