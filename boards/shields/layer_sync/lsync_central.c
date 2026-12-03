/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 *
 * Pushes the active layer to every split peripheral.
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/lsync.h>
#include <zmk/split/central.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

static uint8_t last_layer = 0xFF;
static bool resync;
static int64_t last_resync;

static void lsync_send(uint8_t layer) {
    struct zmk_behavior_binding binding = {
        .behavior_dev = ZMK_LSYNC_BEHAVIOR_NAME,
        .param1 = layer,
    };
    struct zmk_behavior_binding_event event = {
        .position = 0,
        .timestamp = k_uptime_get(),
        .source = ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL,
    };

    for (int i = 0; i < ZMK_SPLIT_CENTRAL_PERIPHERAL_COUNT; i++) {
        zmk_split_central_invoke_behavior(i, &binding, event, true);
    }
}

static void lsync_work_cb(struct k_work *work) {
    uint8_t layer = zmk_keymap_highest_layer_active();

    if (!resync && layer == last_layer) {
        return;
    }

    resync = false;
    last_layer = layer;
    lsync_send(layer);
}

K_WORK_DELAYABLE_DEFINE(lsync_work, lsync_work_cb);

static int lsync_listener(const zmk_event_t *eh) {
    if (as_zmk_layer_state_changed(eh) != NULL) {
        k_work_reschedule(&lsync_work, K_MSEC(10));
        return ZMK_EV_EVENT_BUBBLE;
    }

    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (ev != NULL && ev->source != ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL) {
        /*
         * A half that rebooted missed the last update. Resend at most once every
         * few seconds so ordinary typing does not keep waking the split link.
         */
        int64_t now = k_uptime_get();
        if (now - last_resync >= 5000) {
            last_resync = now;
            resync = true;
            k_work_schedule(&lsync_work, K_MSEC(200));
        }
    }

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(lsync, lsync_listener);
ZMK_SUBSCRIPTION(lsync, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(lsync, zmk_position_state_changed);
