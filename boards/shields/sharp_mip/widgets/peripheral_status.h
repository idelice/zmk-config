/*
 *
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

#include <lvgl.h>
#include <zephyr/kernel.h>
#include "util.h"

/*
 * custom_status_screen.c allocates this struct using the definition in
 * status.h, so the fields shared with that definition must keep their offsets:
 * new fields go after `state`.
 */
struct zmk_widget_status {
    sys_snode_t node;
    lv_obj_t *obj;
    lv_color_t cbuf[CANVAS_SIZE * CANVAS_SIZE];
    struct status_state state;
    lv_obj_t *layer_canvas;
    lv_color_t cbuf_layer[CANVAS_SIZE * CANVAS_SIZE];
    uint8_t layer;
};

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent);
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget);
